#include "rules/duplicate_assignment_pattern_key.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Expression/ExprBuilder.h>
#include <Surelog/Expression/Value.h>
#include <Surelog/SourceCompile/VObjectTypes.h>
#include <uhdm/ExprEval.h>
#include <uhdm/Serializer.h>
#include <uhdm/VpiListener.h>
#include <uhdm/assignment.h>
#include <uhdm/constant.h>
#include <uhdm/operation.h>
#include <uhdm/ref_obj.h>

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using KeySignature = std::vector<std::pair<SL::VObjectType, std::string>>;

void AppendKeySignature(const SL::FileContent* fileContent, SL::NodeId node,
                        KeySignature& signature) {
  signature.emplace_back(fileContent->Type(node), fileContent->SymName(node));
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    AppendKeySignature(fileContent, child, signature);
  }
  signature.emplace_back(SL::VObjectType::slNoType, "");
}

// ExprBuilder can return the unsigned bit pattern for a signed based
// literal. Recover the declared width and radix before interpreting it.
auto SignedBasedLiteral(std::string_view spelling) -> KeySignature {
  const auto apostrophe = spelling.find('\'');
  if (apostrophe == std::string_view::npos ||
      spelling.size() - apostrophe < 4) {
    return {};
  }
  const auto suffix = spelling.substr(apostrophe + 1);
  if (suffix.front() != 's' && suffix.front() != 'S') {
    return {};
  }
  constexpr auto kWordBits = std::numeric_limits<uint64_t>::digits;
  unsigned width = kWordBits;
  if (apostrophe != 0) {
    const auto widthText = spelling.substr(0, apostrophe);
    const auto widthResult =
        std::from_chars(std::to_address(widthText.begin()),
                        std::to_address(widthText.end()), width);
    if (widthResult.ec != std::errc{} ||
        widthResult.ptr != std::to_address(widthText.end()) || width == 0 ||
        width > kWordBits) {
      return {};
    }
  }
  constexpr std::string_view kRadixLetters = "bBoOdDhH";
  constexpr std::array kRadices{2, 8, 10, 16};
  const auto radix = kRadixLetters.find(suffix.at(1));
  if (radix == std::string_view::npos) {
    return {};
  }
  const auto digits = suffix.substr(2);
  uint64_t bits = 0;
  const auto result = std::from_chars(std::to_address(digits.begin()),
                                      std::to_address(digits.end()), bits,
                                      kRadices.at(radix / 2));
  if (result.ec != std::errc{} || result.ptr != std::to_address(digits.end())) {
    return {};
  }
  if (apostrophe == 0) {
    constexpr unsigned kMinimumUnsizedWidth = 32;
    width = std::max(kMinimumUnsizedWidth,
                     static_cast<unsigned>(std::bit_width(bits)));
  }
  const auto mask = std::numeric_limits<uint64_t>::max() >> (kWordBits - width);
  bits &= mask;
  const bool negative = ((bits >> (width - 1)) != 0);
  return {{SL::VObjectType::paConstant_expression,
           negative ? "-" + std::to_string((~bits & mask) + 1)
                    : std::to_string(bits)}};
}

auto GetKeySignature(const SL::FileContent* fileContent, SL::NodeId keyNode,
                     SL::ExprBuilder& expressions) -> KeySignature {
  const auto kKey = fileContent->Child(keyNode);
  const auto literals =
      fileContent->sl_collect_all(kKey, SL::VObjectType::slIntConst);
  for (const auto literal : literals) {
    auto spelling = std::string(fileContent->SymName(literal));
    std::erase(spelling, '_');
    const auto apostrophe = spelling.find('\'');
    if (apostrophe == std::string::npos || spelling.size() - apostrophe < 2 ||
        (spelling.at(apostrophe + 1) != 's' &&
         spelling.at(apostrophe + 1) != 'S')) {
      continue;
    }
    auto node = kKey;
    while (node && node != literal && fileContent->Child(node) &&
           !fileContent->Sibling(fileContent->Child(node))) {
      const auto type = fileContent->Type(node);
      if (type != SL::VObjectType::paConstant_expression &&
          type != SL::VObjectType::paConstant_primary &&
          type != SL::VObjectType::paPrimary_literal) {
        break;
      }
      node = fileContent->Child(node);
    }
    if (node == literal) {
      if (auto signature = SignedBasedLiteral(spelling); !signature.empty()) {
        return signature;
      }
    }
    KeySignature signature;
    AppendKeySignature(fileContent, kKey, signature);
    return signature;
  }
  // Fold only name-free constant expressions: no guessed name resolution.
  if (fileContent->Type(kKey) == SL::VObjectType::paConstant_expression &&
      fileContent->sl_collect_all(kKey, SL::VObjectType::slStringConst)
          .empty()) {
    auto* value = expressions.evalExpr(fileContent, kKey, nullptr, true);
    KeySignature numericSignature;
    if (value != nullptr && value->isValid() &&
        value->getSize() <= std::numeric_limits<uint64_t>::digits &&
        value->getType() != SL::Value::Type::Double &&
        value->getType() != SL::Value::Type::String) {
      numericSignature.emplace_back(SL::VObjectType::paConstant_expression,
                                    value->isNegative()
                                        ? std::to_string(value->getValueL())
                                        : std::to_string(value->getValueUL()));
    }
    if (value != nullptr) {
      expressions.deleteValue(value);
    }
    if (!numericSignature.empty()) {
      return numericSignature;
    }
  }
  KeySignature signature;
  AppendKeySignature(fileContent, kKey, signature);
  return signature;
}
using PatternLocation = std::tuple<std::filesystem::path, unsigned, unsigned>;

auto SourcePath(std::string_view path) -> std::filesystem::path {
  std::error_code error;
  auto canonical = std::filesystem::weakly_canonical(path, error);
  return error ? std::filesystem::path(path).lexically_normal() : canonical;
}

class PatternContexts : public UHDM::VpiListener {
 public:
  void enterOperation(const UHDM::operation* operation,
                      vpiHandle /*handle*/) override {
    evaluator.setDesign(currentDesign());
    if (operation->VpiOpType() != vpiAssignmentPatternOp ||
        operation->VpiFile().empty()) {
      return;
    }
    const PatternLocation location{SourcePath(operation->VpiFile()),
                                   operation->VpiLineNo(),
                                   operation->VpiColumnNo()};
    auto [entry, inserted] = patterns.try_emplace(location, operation);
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
      targets.try_emplace(pattern, target);
    }
  }

  std::map<PatternLocation, const UHDM::operation*> patterns;
  std::map<const UHDM::operation*, const UHDM::any*> targets;
  UHDM::ExprEval evaluator{true};
};
// Accept only module localparams whose dependencies are confined to the same
// module. Definitions of parameterized modules do not reflect instance
// overrides.
auto LocalConstants(const SL::FileContent* fileContent, SL::NodeId pattern,
                    const UHDM::any& target) -> std::set<std::string_view> {
  auto module = fileContent->Parent(pattern);
  for (; module &&
         fileContent->Type(module) != SL::VObjectType::paModule_declaration;
       module = fileContent->Parent(module)) {
    switch (fileContent->Type(module)) {
      case SL::VObjectType::paFunction_declaration:
      case SL::VObjectType::paTask_declaration:
      case SL::VObjectType::paGenerate_region:
      case SL::VObjectType::paGenerate_begin_end_block:
      case SL::VObjectType::paClass_declaration:
        return {};
      default:
        break;
    }
  }
  if (!module ||
      !fileContent
           ->sl_collect_all(module, SL::VObjectType::paEnum_name_declaration)
           .empty() ||
      !fileContent->sl_collect_all(module, SL::VObjectType::paType_declaration)
           .empty()) {
    return {};
  }
  // Surelog can expose this target as a net in its non-elaborated model.
  // Confirm the bound declaration in the AST before treating names as indices.
  if (target.VpiName().empty() || target.VpiFile().empty()) {
    return {};
  }
  const auto targetPath = SourcePath(target.VpiFile());
  SL::NodeId arrayDeclaration;
  for (const auto declaration : fileContent->sl_collect_all(
           module, SL::VObjectType::paVariable_decl_assignment)) {
    const auto name = fileContent->Child(declaration);
    if (!name || fileContent->SymName(name) != target.VpiName()) {
      continue;
    }
    if (arrayDeclaration) {
      return {};
    }
    arrayDeclaration = declaration;
  }
  if (!arrayDeclaration ||
      fileContent->Line(arrayDeclaration) != target.VpiLineNo() ||
      SourcePath(SL::FileSystem::getInstance()->toPath(
          fileContent->getFileId(arrayDeclaration))) != targetPath) {
    return {};
  }
  const auto dimension =
      fileContent->Sibling(fileContent->Child(arrayDeclaration));
  if (!dimension ||
      fileContent->Type(dimension) != SL::VObjectType::paVariable_dimension ||
      !fileContent->Child(dimension) ||
      fileContent->Type(fileContent->Child(dimension)) !=
          SL::VObjectType::paUnpacked_dimension) {
    return {};
  }
  std::set<std::string_view> declaredNames;
  std::map<std::string_view, std::vector<std::string_view>> dependencies;
  const auto declarations =
      fileContent->sl_collect_all(module, SL::VObjectType::paParam_assignment);
  for (const auto declaration : declarations) {
    const auto name = fileContent->Child(declaration);
    if (!name || !declaredNames.insert(fileContent->SymName(name)).second) {
      return {};
    }
    auto parent = fileContent->Parent(declaration);
    while (parent && fileContent->Type(parent) ==
                         SL::VObjectType::paList_of_param_assignments) {
      parent = fileContent->Parent(parent);
    }
    if (parent &&
        fileContent->Type(parent) == SL::VObjectType::paParameter_declaration) {
      continue;
    }
    if (!parent || fileContent->Type(parent) !=
                       SL::VObjectType::paLocal_parameter_declaration) {
      return {};
    }
    for (parent = fileContent->Parent(parent); parent && parent != module;
         parent = fileContent->Parent(parent)) {
      switch (fileContent->Type(parent)) {
        case SL::VObjectType::paPackage_or_generate_item_declaration:
        case SL::VObjectType::paModule_or_generate_item_declaration:
        case SL::VObjectType::paModule_common_item:
        case SL::VObjectType::paModule_or_generate_item:
        case SL::VObjectType::paNon_port_module_item:
          continue;
        default:
          return {};
      }
    }
    const auto expression = fileContent->Sibling(name);
    if (!expression) {
      continue;
    }
    auto& references = dependencies[fileContent->SymName(name)];
    for (const auto reference : fileContent->sl_collect_all(
             expression, SL::VObjectType::slStringConst)) {
      references.push_back(fileContent->SymName(reference));
    }
  }
  // Start with constants with no references. Each pass admits only constants
  // that depend on already proven local constants. Overrides and cycles stay
  // out.
  std::set<std::string_view> names;
  bool foundConstant = true;
  while (foundConstant) {
    foundConstant = false;
    for (const auto& [name, references] : dependencies) {
      if (!names.contains(name) &&
          std::ranges::all_of(references, [&names](std::string_view reference) {
            return names.contains(reference);
          })) {
        names.insert(name);
        foundConstant = true;
      }
    }
  }
  return names;
}

auto ResolveIndex(const SL::FileContent* fileContent, SL::NodeId key,
                  const UHDM::operation* pattern, UHDM::ExprEval& evaluator,
                  const std::set<std::string_view>& constants) -> KeySignature {
  auto expression = fileContent->Child(key);
  while (expression &&
         fileContent->Type(expression) != SL::VObjectType::slStringConst) {
    switch (fileContent->Type(expression)) {
      case SL::VObjectType::paConstant_expression:
      case SL::VObjectType::paConstant_primary:
      case SL::VObjectType::paPrimary_literal:
        break;
      default:
        return {};
    }
    const auto child = fileContent->Child(expression);
    if (!child || fileContent->Sibling(child)) {
      return {};
    }
    expression = child;
  }
  if (!expression || !constants.contains(fileContent->SymName(expression))) {
    return {};
  }
  UHDM::Serializer scratch;
  auto* reference = scratch.MakeRef_obj();
  reference->VpiName(fileContent->SymName(expression));
  // The evaluator takes the source scope separately from the scratch reference.
  const UHDM::any* scope = pattern;
  while (scope != nullptr && scope->VpiType() != vpiModule) {
    scope = scope->VpiParent();
  }
  bool invalid = false;
  const auto* reduced =
      evaluator.reduceExpr(reference, invalid, scope, pattern, true);
  const auto* value = any_cast<const UHDM::constant*>(reduced);
  if (invalid || value == nullptr || value->VpiSize() <= 0 ||
      value->VpiSize() > std::numeric_limits<int64_t>::digits + 1) {
    return {};
  }
  const auto number = value->VpiValue().starts_with("UINT:")
                          ? std::to_string(evaluator.get_uvalue(invalid, value))
                          : std::to_string(evaluator.get_value(invalid, value));
  if (invalid) {
    return {};
  }
  return {{SL::VObjectType::paConstant_expression, number}};
}
void CheckPatterns(const SL::FileContent* fileContent,
                   PatternContexts& contexts, SL::ErrorContainer* errors,
                   SL::SymbolTable* symbols) {
  if (fileContent == nullptr || errors == nullptr || symbols == nullptr ||
      !fileContent->getRootNode()) {
    return;
  }
  SL::ExprBuilder expressions;
  expressions.seterrorReporting(errors, symbols);
  for (const auto assignmentPatternNode : fileContent->sl_collect_all(
           fileContent->getRootNode(), SL::VObjectType::paAssignment_pattern)) {
    const auto path = SL::FileSystem::getInstance()->toPath(
        fileContent->getFileId(assignmentPatternNode));
    const auto match = contexts.patterns.find(
        {SourcePath(path), fileContent->Line(assignmentPatternNode),
         fileContent->Column(assignmentPatternNode)});
    const auto* pattern =
        match == contexts.patterns.end() ? nullptr : match->second;
    const auto target = contexts.targets.find(pattern);
    const auto constants =
        target != contexts.targets.end()
            ? LocalConstants(fileContent, assignmentPatternNode,
                             *target->second)
            : std::set<std::string_view>{};
    std::set<KeySignature> seenKeys;
    // Only direct children belong to this pattern; nested patterns are
    // checked separately by the outer traversal.
    for (auto patternKey = fileContent->Child(assignmentPatternNode);
         patternKey; patternKey = fileContent->Sibling(patternKey)) {
      const auto kType = fileContent->Type(patternKey);
      if ((kType != SL::VObjectType::paStructure_pattern_key &&
           kType != SL::VObjectType::paArray_pattern_key) ||
          !fileContent->Child(patternKey)) {
        continue;
      }
      auto signature = constants.empty()
                           ? KeySignature{}
                           : ResolveIndex(fileContent, patternKey, pattern,
                                          contexts.evaluator, constants);
      if (signature.empty()) {
        signature = GetKeySignature(fileContent, patternKey, expressions);
      }
      if (!seenKeys.insert(std::move(signature)).second) {
        ReportError(fileContent, patternKey, "",
                    verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY,
                    errors, symbols);
      }
    }
  }
}

}  // namespace

void CheckDuplicateAssignmentPatternKey(
    std::span<const SL::FileContent* const> sourceFiles,
    const vpiHandle& uhdmDesign, SL::ErrorContainer* errors,
    SL::SymbolTable* symbols) {
  if (sourceFiles.empty() || errors == nullptr || symbols == nullptr) {
    return;
  }
  PatternContexts contexts;
  if (uhdmDesign != nullptr) {
    contexts.listenDesigns({uhdmDesign});
  }
  for (const auto* fileContent : sourceFiles) {
    CheckPatterns(fileContent, contexts, errors, symbols);
  }
}
