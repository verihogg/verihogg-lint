#include "rules/always_assignment_kind.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
auto UpdateLocation(const SL::FileContent* fileContent, SL::NodeId node)
    -> SL::NodeId {
  using enum SL::VObjectType;
  if (fileContent->Type(node) != paExpression) {
    return node;
  }
  // Surelog uses Expression for updates used as values. Parenthesized
  // assignments retain the lvalue and RHS but omit the assignment operator.
  const auto first = fileContent->Child(node);
  const auto second = first ? fileContent->Sibling(first) : SL::NodeId{};
  if (!second || fileContent->Sibling(second)) {
    return SL::InvalidNodeId;
  }
  if (fileContent->Type(first) == paVariable_lvalue &&
      fileContent->Type(second) == paExpression) {
    return first;
  }
  const auto isIncrementOrDecrement = [](SL::VObjectType type) {
    return type == paIncDec_PlusPlus || type == paIncDec_MinusMinus;
  };
  return (fileContent->Type(first) == paVariable_lvalue &&
          isIncrementOrDecrement(fileContent->Type(second))) ||
                 (isIncrementOrDecrement(fileContent->Type(first)) &&
                  fileContent->Type(second) == paVariable_lvalue)
             ? node
             : SL::InvalidNodeId;
}

auto FindOwningAlways(const SL::FileContent* fileContent, SL::NodeId node)
    -> SL::NodeId {
  for (auto child = node, parent = fileContent->Parent(node); parent;
       child = parent, parent = fileContent->Parent(parent)) {
    const auto kType = fileContent->Type(parent);
    // A for loop's initialization, condition and step are immediate updates;
    // only its body is subject to the surrounding always block's policy.
    if (kType == SL::VObjectType::paLoop_statement &&
        fileContent->Type(fileContent->Child(parent)) ==
            SL::VObjectType::paFOR &&
        fileContent->Type(child) != SL::VObjectType::paStatement_or_null) {
      return SL::InvalidNodeId;
    }
    if (kType == SL::VObjectType::paAlways_construct) {
      return parent;
    }
    if (kType == SL::VObjectType::paFunction_declaration ||
        kType == SL::VObjectType::paTask_declaration ||
        kType == SL::VObjectType::paClass_declaration ||
        kType == SL::VObjectType::paInitial_construct) {
      break;
    }
  }
  return SL::InvalidNodeId;
}
}  // namespace

void CheckAlwaysAssignmentKind(const SL::FileContent* fileContent,
                               SL::ErrorContainer* errors,
                               SL::SymbolTable* symbols) {
  if (fileContent == nullptr || errors == nullptr || symbols == nullptr ||
      !fileContent->getRootNode()) {
    return;
  }
  const SL::VObjectTypeUnorderedSet assignmentTypes = {
      SL::VObjectType::paBlocking_assignment,
      SL::VObjectType::paNonblocking_assignment,
      SL::VObjectType::paInc_or_dec_expression, SL::VObjectType::paExpression};
  for (const auto kAssignmentNode : fileContent->sl_collect_all(
           fileContent->getRootNode(), assignmentTypes)) {
    const auto kLocation = UpdateLocation(fileContent, kAssignmentNode);
    if (!kLocation) {
      continue;
    }
    const auto kAlwaysNode = FindOwningAlways(fileContent, kAssignmentNode);
    if (!kAlwaysNode) {
      continue;
    }
    const auto kKeyword = fileContent->Child(kAlwaysNode);
    const auto kKeywordType = fileContent->Type(kKeyword);
    const bool kIsBlocking = fileContent->Type(kAssignmentNode) !=
                             SL::VObjectType::paNonblocking_assignment;
    if (kIsBlocking && kKeywordType == SL::VObjectType::paALWAYS_FF) {
      ReportError(fileContent, kLocation,
                  "always_ff requires non-blocking assignments",
                  verihogg_lint::LINT_ALWAYS_ASSIGNMENT_KIND, errors, symbols);
    } else if (!kIsBlocking && kKeywordType == SL::VObjectType::paALWAYS_COMB) {
      ReportError(fileContent, kLocation,
                  "always_comb requires blocking assignments",
                  verihogg_lint::LINT_ALWAYS_ASSIGNMENT_KIND, errors, symbols);
    }
  }
}
