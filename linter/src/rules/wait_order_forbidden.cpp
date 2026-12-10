#include "rules/wait_order_forbidden.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

bool IsWaitOrderStatement(const SL::FileContent* fc, SL::NodeId waitStmt) {
  int stringCount = 0;
  for (auto c = fc->Child(waitStmt); c != SL::InvalidNodeId;
       c = fc->Sibling(c)) {
    if (fc->Type(c) == SL::VObjectType::slStringConst) {
      ++stringCount;
    }
  }
  return stringCount >= 2;
}

}  // namespace

void CheckWaitOrderForbidden(const SURELOG::FileContent* fileContent,
                             SURELOG::ErrorContainer* errors,
                             SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  const auto root = fileContent->getRootNode();
  for (auto ws : fileContent->sl_collect_all(
           root, SURELOG::VObjectType::paWait_statement)) {
    if (IsWaitOrderStatement(fileContent, ws)) {
      ReportError(fileContent, ws, "wait_order",
                  verihogg_lint::LINT_WAIT_ORDER_FORBIDDEN, errors, symbols);
    }
  }
}
