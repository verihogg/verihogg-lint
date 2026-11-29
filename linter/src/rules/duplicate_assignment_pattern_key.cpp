#include "rules/duplicate_assignment_pattern_key.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Library/Library.h>
#include <Surelog/SourceCompile/VObjectTypes.h>
#include <uhdm/VpiListener.h>
#include <uhdm/assignment.h>
#include <uhdm/module_inst.h>
#include <uhdm/operation.h>
#include <uhdm/ref_obj.h>

#include <compare>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

#include "duplicate_assignment_pattern_key_numeric.h"
#include "duplicate_assignment_pattern_key_resolution.h"
#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace ln0813::detail {
namespace {

void AppendKeySignature(const SL::FileContent* fileContent, SL::NodeId node,
                        KeySignature& signature) {
  signature.emplace_back(fileContent->Type(node), fileContent->SymName(node));
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    AppendKeySignature(fileContent, child, signature);
  }
  signature.emplace_back(SL::VObjectType::slNoType, "");
}

// Both parent walks collect named blocks from the innermost out.
struct BlockIdentity {
  std::string_view name;
  std::filesystem::path sourcePath;
  unsigned line;
  unsigned column;

  auto operator<=>(const BlockIdentity&) const = default;
};
using BlockChain = std::vector<BlockIdentity>;
struct ScopedLocation {
  std::string moduleDefinition;
  BlockChain blocks;
  std::filesystem::path sourcePath;
  unsigned line;
  unsigned column;

  auto operator<=>(const ScopedLocation&) const = default;
};

auto SourcePath(std::string_view path) -> std::filesystem::path {
  std::error_code error;
  auto canonical = std::filesystem::weakly_canonical(path, error);
  return error ? std::filesystem::path(path).lexically_normal() : canonical;
}

auto EnclosingModule(const SL::FileContent* file, SL::NodeId node)
    -> SL::NodeId {
  while (node && file->Type(node) != SL::VObjectType::paModule_declaration) {
    node = file->Parent(node);
  }
  return node;
}

auto ModuleDefinitionName(const SL::FileContent* file, SL::NodeId module)
    -> std::string {
  using enum SL::VObjectType;
  if (!module || file->getLibrary() == nullptr) {
    return {};
  }
  const auto header = file->Child(module);
  if (!header || (file->Type(header) != paModule_ansi_header &&
                  file->Type(header) != paModule_nonansi_header)) {
    return {};
  }
  const auto keyword = file->Child(header);
  const auto name = keyword ? file->Sibling(keyword) : SL::NodeId{};
  if (!name || file->Type(name) != slStringConst) {
    return {};
  }
  return std::string(file->getLibrary()->getName()) + "@" +
         std::string(file->SymName(name));
}

auto AstBlocks(const SL::FileContent* file, SL::NodeId pattern) -> BlockChain {
  using enum SL::VObjectType;
  BlockChain blocks;
  for (auto node = file->Parent(pattern);
       node && file->Type(node) != paModule_declaration;
       node = file->Parent(node)) {
    const auto type = file->Type(node);
    if (type == paSeq_block || type == paPar_block) {
      const auto name = file->Child(node);
      if (name && file->Type(name) == slStringConst) {
        blocks.emplace_back(file->SymName(name), std::filesystem::path{}, 0, 0);
      } else {
        const auto path =
            SL::FileSystem::getInstance()->toPath(file->getFileId(node));
        blocks.emplace_back(std::string_view{}, SourcePath(path),
                            file->Line(node), file->Column(node));
      }
    }
  }
  return blocks;
}

auto AstLocation(const SL::FileContent* file, SL::NodeId node)
    -> ScopedLocation {
  const auto path =
      SL::FileSystem::getInstance()->toPath(file->getFileId(node));
  return {ModuleDefinitionName(file, EnclosingModule(file, node)),
          AstBlocks(file, node), SourcePath(path), file->Line(node),
          file->Column(node)};
}

auto UhdmLocation(const UHDM::any& node) -> std::optional<ScopedLocation> {
  if (node.VpiFile().empty()) {
    return {};
  }
  BlockChain blocks;
  const UHDM::any* owner = node.VpiParent();
  while (owner != nullptr && owner->VpiType() != vpiModule) {
    if (owner->VpiType() == vpiNamedBegin || owner->VpiType() == vpiNamedFork) {
      blocks.emplace_back(owner->VpiName(), std::filesystem::path{}, 0, 0);
    } else if (owner->VpiType() == vpiBegin || owner->VpiType() == vpiFork) {
      blocks.emplace_back(std::string_view{}, SourcePath(owner->VpiFile()),
                          owner->VpiLineNo(), owner->VpiColumnNo());
    }
    owner = owner->VpiParent();
  }
  const auto* module = any_cast<const UHDM::module_inst*>(owner);
  if (module == nullptr || module->VpiDefName().empty()) {
    return {};
  }
  // Two expansions can have the same physical file and source position.
  return ScopedLocation{std::string(module->VpiDefName()), std::move(blocks),
                        SourcePath(node.VpiFile()), node.VpiLineNo(),
                        node.VpiColumnNo()};
}

class PatternContexts : public UHDM::VpiListener {
 public:
  void enterOperation(const UHDM::operation* operation,
                      vpiHandle /*handle*/) override {
    if (operation->VpiOpType() != vpiAssignmentPatternOp) {
      return;
    }
    const auto location = UhdmLocation(*operation);
    if (!location) {
      return;
    }
    auto [entry, inserted] = patterns.try_emplace(*location, operation);
    if (!inserted && entry->second != operation) {
      entry->second = nullptr;
    }
  }

  void enterAssignment(const UHDM::assignment* assignment,
                       vpiHandle /*handle*/) override {
    const auto* pattern = any_cast<const UHDM::operation*>(assignment->Rhs());
    const auto* reference = any_cast<const UHDM::ref_obj*>(assignment->Lhs());
    if (pattern == nullptr || pattern->VpiOpType() != vpiAssignmentPatternOp ||
        reference == nullptr) {
      return;
    }
    if (const auto* target = reference->Actual_group()) {
      auto [entry, inserted] = targets.try_emplace(pattern, target);
      if (!inserted && entry->second != target) {
        entry->second = nullptr;
      }
    }
  }

  std::map<ScopedLocation, const UHDM::operation*> patterns;
  std::map<const UHDM::operation*, const UHDM::any*> targets;
};
auto TypedPatternBody(const SL::FileContent* file, SL::NodeId cast)
    -> SL::NodeId {
  using enum SL::VObjectType;
  if (!cast || file->Type(cast) != paCast) {
    return {};
  }
  const auto type = file->Child(cast);
  const auto body = type ? file->Sibling(type) : SL::NodeId{};
  return type && file->Type(type) == paCasting_type && body &&
                 file->Type(body) == paConcatenation && !file->Sibling(body)
             ? body
             : SL::NodeId{};
}

auto FindLvalueDeclaration(const SL::FileContent* file, SL::NodeId assignment,
                           SL::NodeId rhs, size_t nested,
                           Declarations& declarations) -> PatternTarget {
  using enum SL::VObjectType;
  const auto lhs = file->Child(assignment);
  if (!lhs ||
      (file->Type(lhs) != paVariable_lvalue &&
       file->Type(lhs) != paNet_lvalue) ||
      file->Sibling(rhs)) {
    return {};
  }
  const bool netLvalue = file->Type(lhs) == paNet_lvalue;
  auto expression = file->Sibling(lhs);
  if (file->Type(assignment) == paOperator_assignment) {
    if (!expression || file->Type(expression) != paAssignOp_Assign) {
      return {};
    }
    expression = file->Sibling(expression);
  }
  if (expression != rhs) {
    return {};
  }
  const auto identifier = file->Child(lhs);
  const auto select = identifier ? file->Sibling(identifier) : SL::NodeId{};
  if (!identifier ||
      file->Type(identifier) != paPs_or_hierarchical_identifier || !select ||
      file->Type(select) != (netLvalue ? paConstant_select : paSelect) ||
      file->Sibling(select)) {
    return {};
  }
  const auto name = file->Child(identifier);
  const auto bits = file->Child(select);
  if (!name || file->Type(name) != slStringConst || file->Sibling(name) ||
      !bits ||
      file->Type(bits) != (netLvalue ? paConstant_bit_select : paBit_select) ||
      file->Sibling(bits)) {
    return {};
  }
  for (auto index = file->Child(bits); index; index = file->Sibling(index)) {
    if (file->Type(index) !=
        (netLvalue ? paConstant_expression : paExpression)) {
      return {};
    }
    ++nested;
  }
  const auto declaration = declarations.Find(file, lhs, file->SymName(name));
  return declaration &&
                 (file->Type(declaration) == paVariable_decl_assignment ||
                  file->Type(declaration) == paNet_decl_assignment ||
                  IsPortName(file, declaration))
             ? PatternTarget{declaration, nested, {}}
             : PatternTarget{};
}

auto FindArrayDeclaration(const SL::FileContent* file, SL::NodeId pattern,
                          const PatternContexts& contexts,
                          Declarations& declarations) -> PatternTarget {
  using enum SL::VObjectType;
  size_t nested = 0;
  SL::NodeId previous;
  for (auto node = pattern; node; previous = node, node = file->Parent(node)) {
    switch (file->Type(node)) {
      case paAssignment_pattern: {
        if (node != pattern) {
          ++nested;
        }
        const auto match = contexts.patterns.find(AstLocation(file, node));
        if (match == contexts.patterns.end() || match->second == nullptr) {
          break;
        }
        const auto binding = contexts.targets.find(match->second);
        if (binding == contexts.targets.end() || binding->second == nullptr) {
          break;
        }
        const auto& target = *binding->second;
        const auto module = EnclosingModule(file, node);
        const auto targetLocation = UhdmLocation(target);
        if (!module || !targetLocation) {
          return {};
        }
        SL::NodeId found;
        for (const auto kind :
             {paVariable_decl_assignment, paNet_decl_assignment}) {
          for (const auto declaration : file->sl_collect_all(module, kind)) {
            const auto name = file->Child(declaration);
            if (name && file->SymName(name) == target.VpiName() &&
                AstLocation(file, declaration) == *targetLocation) {
              if (found) {
                return {};
              }
              found = declaration;
            }
          }
        }
        // Surelog may bind a reference to a later shadowing declaration.
        // Accept its semantic target only when lexical lookup at the pattern
        // confirms the same declaration; otherwise use the AST lvalue path.
        if (found && declarations.Find(file, node, target.VpiName()) == found) {
          return {found, nested};
        }
        break;  // Ports may only be identifiable by their lexical AST binding.
      }
      case paVariable_decl_assignment:
      case paNet_decl_assignment:
        return {node, nested};
      case paAnsi_port_declaration:
        return {AnsiPortName(file, node), nested};
      case paConcatenation:
        if (TypedPatternBody(file, file->Parent(node)) != node) {
          return {};
        }
        if (node != pattern) {
          ++nested;
        }
        break;
      case paCast:
        if (TypedPatternBody(file, node) == previous) {
          return {{}, nested, file->Child(node)};
        }
        return {};
      case paOperator_assignment:
      case paNonblocking_assignment:
      case paNet_assignment:
      case paVariable_assignment:
        return FindLvalueDeclaration(file, node, previous, nested,
                                     declarations);
      case paAssignment_pattern_expression:
      case paConstant_assignment_pattern_expression:
      case paConstant_primary:
      case paConstant_expression:
      case paPrimary:
      case paExpression:
        if (file->Child(node) != previous || file->Sibling(previous)) {
          return {};
        }
        break;
      default:
        return {};
    }
  }
  return {};
}

auto EvaluatedKey(const SL::FileContent* file, SL::NodeId key,
                  const IndexContext& context, Declarations& declarations)
    -> std::optional<KeySignature> {
  if (std::holds_alternative<UnknownIndex>(context)) {
    return {};
  }
  const auto* associative = std::get_if<AssociativeArrayIndex>(&context);
  const auto width =
      associative ? std::optional{associative->type.width} : std::nullopt;
  if (auto value = declarations.Evaluate(file, key, width.value_or(0))) {
    return NumericSignature(std::move(*value), width);
  }
  return {};
}

void CheckPattern(const SL::FileContent* file, SL::NodeId pattern,
                  const PatternContexts& contexts, Declarations& declarations,
                  SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  const auto target =
      FindArrayDeclaration(file, pattern, contexts, declarations);
  const auto index = ArrayIndex(file, target, declarations);
  std::set<KeySignature> seenKeys;
  // Only direct keys belong here; each nested pattern is checked separately.
  for (auto label = file->Child(pattern); label; label = file->Sibling(label)) {
    const auto kind = file->Type(label);
    const auto key = file->Child(label);
    const bool typedLabel = kind == SL::VObjectType::paArray_member_label;
    if (kind != SL::VObjectType::paStructure_pattern_key &&
        kind != SL::VObjectType::paArray_pattern_key && !typedLabel) {
      continue;
    }
    if (!key && !typedLabel) {
      continue;
    }
    KeySignature signature;
    if (!key) {
      // Surelog represents a typed pattern's default label without a child.
      signature.emplace_back(SL::VObjectType::paArray_member_label, "default");
    } else if (auto evaluated = EvaluatedKey(file, key, index, declarations)) {
      signature = std::move(*evaluated);
    } else {
      AppendKeySignature(file, key, signature);
    }
    if (!seenKeys.insert(std::move(signature)).second) {
      ReportError(file, label, "",
                  verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY, errors,
                  symbols);
    }
  }
}

void CheckPatterns(const SL::FileContent* file, const PatternContexts& contexts,
                   Declarations& declarations, SL::ErrorContainer* errors,
                   SL::SymbolTable* symbols) {
  if (file == nullptr || errors == nullptr || symbols == nullptr ||
      !file->getRootNode()) {
    return;
  }
  for (const auto pattern : file->sl_collect_all(
           file->getRootNode(), SL::VObjectType::paAssignment_pattern)) {
    CheckPattern(file, pattern, contexts, declarations, errors, symbols);
  }
  for (const auto cast :
       file->sl_collect_all(file->getRootNode(), SL::VObjectType::paCast)) {
    if (const auto body = TypedPatternBody(file, cast)) {
      CheckPattern(file, body, contexts, declarations, errors, symbols);
    }
  }
}

}  // namespace
}  // namespace ln0813::detail

void CheckDuplicateAssignmentPatternKey(
    std::span<const SL::FileContent* const> sourceFiles,
    const vpiHandle& uhdmDesign, SL::ErrorContainer* errors,
    SL::SymbolTable* symbols) {
  if (sourceFiles.empty() || errors == nullptr || symbols == nullptr) {
    return;
  }
  ln0813::detail::PatternContexts contexts;
  if (uhdmDesign != nullptr) {
    contexts.listenDesigns({uhdmDesign});
  }
  ln0813::detail::Declarations declarations(sourceFiles);
  for (const auto* fileContent : sourceFiles) {
    ln0813::detail::CheckPatterns(fileContent, contexts, declarations, errors,
                                  symbols);
  }
}
