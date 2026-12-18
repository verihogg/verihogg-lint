#include "rules/wildcard_index_forbidden.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

bool IsEmptyAssociative(const SL::FileContent* fc, SL::NodeId dim) {
  return fc->Child(dim) == SL::InvalidNodeId;
}

}  // namespace

void CheckWildcardIndexForbidden(const SURELOG::FileContent* fileContent,
                                 SURELOG::ErrorContainer* errors,
                                 SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  auto root = fileContent->getRootNode();
  for (auto dim : fileContent->sl_collect_all(
           root, SL::VObjectType::paAssociative_dimension)) {
    if (IsEmptyAssociative(fileContent, dim)) {
      ReportError(fileContent, dim, "*",
                  verihogg_lint::LINT_WILDCARD_INDEX_FORBIDDEN, errors,
                  symbols);
    }
  }
}
