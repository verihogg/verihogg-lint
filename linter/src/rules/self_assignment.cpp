#include "rules/self_assignment.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <string_view>
#include <utility>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using ReferencePath = std::vector<std::pair<SL::VObjectType, std::string_view>>;

// Accept only direct references and side-effect-free, simple selectors.
// Wrapper nodes differ between lvalues and expressions; index boundaries
// matter.
auto AppendReference(const SL::FileContent* fileContent, SL::NodeId node,
                     ReferencePath& path, bool insideIndex = false) -> bool {
  const auto kType = fileContent->Type(node);
  if (kType == SL::VObjectType::paVariable_lvalue) {
    const auto kBase = fileContent->Child(node);
    if (!kBase || fileContent->Type(kBase) !=
                      SL::VObjectType::paPs_or_hierarchical_identifier) {
      return false;
    }
  }
  if (kType == SL::VObjectType::slStringConst ||
      kType == SL::VObjectType::slIntConst) {
    // A bare name in an index can denote a no-argument function call.
    // Without binding information, only integer literal indices are safe.
    if (insideIndex && kType != SL::VObjectType::slIntConst) {
      return false;
    }
    path.emplace_back(kType, fileContent->SymName(node));
    return true;
  }
  switch (kType) {
    case SL::VObjectType::paVariable_lvalue:
    case SL::VObjectType::paPs_or_hierarchical_identifier:
    case SL::VObjectType::paExpression:
    case SL::VObjectType::paConstant_expression:
    case SL::VObjectType::paPrimary:
    case SL::VObjectType::paConstant_primary:
    case SL::VObjectType::paPrimary_literal:
    case SL::VObjectType::paComplex_func_call:
    case SL::VObjectType::paSelect:
    case SL::VObjectType::paBit_select:
      break;
    default:
      return false;
  }
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    if (kType == SL::VObjectType::paBit_select) {
      path.emplace_back(kType, "[");
    }
    if (!AppendReference(
            fileContent, child, path,
            insideIndex || kType == SL::VObjectType::paBit_select)) {
      return false;
    }
    if (kType == SL::VObjectType::paBit_select) {
      path.emplace_back(kType, "]");
    }
  }
  return true;
}
}  // namespace

void CheckSelfAssignment(const SL::FileContent* fileContent,
                         SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  if (fileContent == nullptr || errors == nullptr || symbols == nullptr ||
      !fileContent->getRootNode()) {
    return;
  }
  const SL::VObjectTypeUnorderedSet assignmentTypes = {
      SL::VObjectType::paOperator_assignment,
      SL::VObjectType::paNonblocking_assignment};
  for (const auto kAssignmentNode : fileContent->sl_collect_all(
           fileContent->getRootNode(), assignmentTypes)) {
    const auto kLeftExpression = fileContent->Child(kAssignmentNode);
    if (!kLeftExpression || fileContent->Type(kLeftExpression) !=
                                SL::VObjectType::paVariable_lvalue) {
      continue;
    }
    auto rightExpression = fileContent->Sibling(kLeftExpression);
    if (fileContent->Type(kAssignmentNode) ==
        SL::VObjectType::paOperator_assignment) {
      if (!rightExpression || fileContent->Type(rightExpression) !=
                                  SL::VObjectType::paAssignOp_Assign) {
        continue;
      }
      rightExpression = fileContent->Sibling(rightExpression);
    }
    if (!rightExpression ||
        fileContent->Type(rightExpression) != SL::VObjectType::paExpression ||
        fileContent->Sibling(rightExpression)) {
      continue;
    }
    ReferencePath leftPath;
    ReferencePath rightPath;
    // Both paths are interpreted at this same lexical assignment site.
    // Do not equate aliases, different qualifications, or computed expressions.
    if (AppendReference(fileContent, kLeftExpression, leftPath) &&
        AppendReference(fileContent, rightExpression, rightPath) &&
        !leftPath.empty() && leftPath == rightPath) {
      ReportError(fileContent, kAssignmentNode, "",
                  verihogg_lint::LINT_SELF_ASSIGNMENT, errors, symbols);
    }
  }
}
