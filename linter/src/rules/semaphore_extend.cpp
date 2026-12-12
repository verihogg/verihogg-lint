#include "rules/semaphore_extend.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <string>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

SL::NodeId FindPrimaryString(const SL::FileContent* fc, SL::NodeId node) {
  if (node == SL::InvalidNodeId) {
    return SL::InvalidNodeId;
  }
  if (fc->Type(node) == SL::VObjectType::slStringConst) {
    return node;
  }
  for (auto c = fc->Child(node); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    auto s = FindPrimaryString(fc, c);
    if (s != SL::InvalidNodeId) {
      return s;
    }
  }
  return SL::InvalidNodeId;
}

bool ExtendsSemaphore(const SL::FileContent* fc, SL::NodeId classNode) {
  for (auto c = fc->Child(classNode); c != SL::InvalidNodeId;
       c = fc->Sibling(c)) {
    const auto t = fc->Type(c);

    if (t == SL::VObjectType::paEXTENDS) {
      if (fc->Child(c) != SL::InvalidNodeId) {
        auto name = FindPrimaryString(fc, c);
        if (name != SL::InvalidNodeId &&
            std::string(fc->SymName(name)) == "semaphore") {
          return true;
        }
      }
      auto next = fc->Sibling(c);
      if (next != SL::InvalidNodeId) {
        auto name = FindPrimaryString(fc, next);
        if (name != SL::InvalidNodeId &&
            std::string(fc->SymName(name)) == "semaphore") {
          return true;
        }
      }
      return false;
    }

    if (t == SL::VObjectType::paSEMICOLON) {
      return false;
    }
  }
  return false;
}

}  // namespace

void CheckSemaphoreExtend(const SURELOG::FileContent* fileContent,
                          SURELOG::ErrorContainer* errors,
                          SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  const auto root = fileContent->getRootNode();
  for (auto classNode : fileContent->sl_collect_all(
           root, SL::VObjectType::paClass_declaration)) {
    if (ExtendsSemaphore(fileContent, classNode)) {
      ReportError(fileContent, classNode, "class",
                  verihogg_lint::LINT_SEMAPHORE_EXTEND, errors, symbols);
    }
  }
}
