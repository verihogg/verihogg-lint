#include "rules/nonblocking_assignment_in_function.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "main/lint_rules.h"
#include "utils/ast_utils.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

void CheckNonblockingAssignmentInFunction(const SL::FileContent* fileContent,
                                          SL::ErrorContainer* errors,
                                          SL::SymbolTable* symbols) {
  if (fileContent == nullptr || errors == nullptr || symbols == nullptr) {
    return;
  }

  const SL::NodeId kRootNode = fileContent->getRootNode();
  if (!kRootNode) {
    return;
  }

  for (const SL::NodeId kAssignmentNode : fileContent->sl_collect_all(
           kRootNode, SL::VObjectType::paNonblocking_assignment)) {
    // Surelog represents function new separately from ordinary function bodies.
    if (!FindAncestorOfType(fileContent, kAssignmentNode,
                            SL::VObjectType::paFunction_body_declaration) &&
        !FindAncestorOfType(fileContent, kAssignmentNode,
                            SL::VObjectType::paClass_constructor_declaration)) {
      continue;
    }

    ReportError(fileContent, kAssignmentNode, "",
                verihogg_lint::LINT_NONBLOCKING_ASSIGNMENT_IN_FUNCTION, errors,
                symbols);
  }
}
