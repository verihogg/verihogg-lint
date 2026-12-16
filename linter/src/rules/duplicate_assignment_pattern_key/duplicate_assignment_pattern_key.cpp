#include "rules/duplicate_assignment_pattern_key.h"

#include <Surelog/SourceCompile/VObjectTypes.h>

#include <optional>
#include <set>
#include <span>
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
  if (expression && file->Type(expression) == paDelay_or_event_control) {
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

auto FindPatternTarget(const SL::FileContent* file, SL::NodeId pattern,
                       Declarations& declarations) -> PatternTarget {
  using enum SL::VObjectType;
  size_t nested = 0;
  SL::NodeId previous;
  for (auto node = pattern; node; previous = node, node = file->Parent(node)) {
    switch (file->Type(node)) {
      case paAssignment_pattern:
        if (node != pattern) {
          ++nested;
        }
        break;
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
      case paBlocking_assignment:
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
      associative ? std::optional{associative->width} : std::nullopt;
  if (auto value = declarations.Evaluate(file, key, width.value_or(0))) {
    return NumericSignature(std::move(*value), width);
  }
  return {};
}

void CheckPattern(const SL::FileContent* file, SL::NodeId pattern,
                  Declarations& declarations, SL::ErrorContainer* errors,
                  SL::SymbolTable* symbols) {
  const auto target = FindPatternTarget(file, pattern, declarations);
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

void CheckPatterns(const SL::FileContent* file, Declarations& declarations,
                   SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  using enum SL::VObjectType;
  if (file == nullptr || !file->getRootNode()) {
    return;
  }
  static const SL::VObjectTypeUnorderedSet kPatternNodes{paAssignment_pattern,
                                                         paCast};
  const auto candidates =
      file->sl_collect_all(file->getRootNode(), kPatternNodes);
  // Keep the existing diagnostic order for ordinary and explicitly typed
  // patterns.
  for (const auto node : candidates) {
    if (file->Type(node) == paAssignment_pattern) {
      CheckPattern(file, node, declarations, errors, symbols);
    }
  }
  for (const auto node : candidates) {
    if (const auto body = TypedPatternBody(file, node)) {
      CheckPattern(file, body, declarations, errors, symbols);
    }
  }
}

}  // namespace
}  // namespace ln0813::detail

void CheckDuplicateAssignmentPatternKey(
    std::span<const SL::FileContent* const> sourceFiles,
    SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  if (sourceFiles.empty() || errors == nullptr || symbols == nullptr) {
    return;
  }
  ln0813::detail::Declarations declarations(sourceFiles);
  for (const auto* fileContent : sourceFiles) {
    ln0813::detail::CheckPatterns(fileContent, declarations, errors, symbols);
  }
}
