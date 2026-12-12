#include "rules/clocking_block_named.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstdint>

#include "main/lint_rules.h"
#include "rules/clocking_block_named.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

enum class HeaderKind : std::uint8_t { kNone, kName, kEvent };

HeaderKind ScanHeader(const SL::FileContent* fc, SL::NodeId node) {
  if (node == SL::InvalidNodeId) {
    return HeaderKind::kNone;
  }
  const auto t = fc->Type(node);
  if (t == SL::VObjectType::slStringConst) {
    return HeaderKind::kName;
  }
  if (t == SL::VObjectType::paClocking_event) {
    return HeaderKind::kEvent;
  }
  for (auto c = fc->Child(node); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    auto r = ScanHeader(fc, c);
    if (r != HeaderKind::kNone) {
      return r;
    }
  }
  return HeaderKind::kNone;
}

bool HasClockingName(const SL::FileContent* fc, SL::NodeId clockingNode) {
  return ScanHeader(fc, clockingNode) == HeaderKind::kName;
}

}  // namespace

void CheckClockingBlockNamed(const SURELOG::FileContent* fileContent,
                             SURELOG::ErrorContainer* errors,
                             SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  const auto root = fileContent->getRootNode();
  for (auto clocking : fileContent->sl_collect_all(
           root, SL::VObjectType::paClocking_declaration)) {
    if (!HasClockingName(fileContent, clocking)) {
      ReportError(fileContent, clocking, "clocking",
                  verihogg_lint::LINT_CLOCKING_BLOCK_NAMED, errors, symbols);
    }
  }
}
