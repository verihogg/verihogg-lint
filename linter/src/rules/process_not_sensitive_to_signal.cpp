#include "rules/process_not_sensitive_to_signal.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <string>
#include <unordered_set>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

bool IsEdgeKeyword(SL::VObjectType t) {
  return t == SL::VObjectType::paPOSEDGE || t == SL::VObjectType::paNEGEDGE ||
         t == SL::VObjectType::paEdge_identifier ||
         t == SL::VObjectType::paEdge_indicator ||
         t == SL::VObjectType::paEdge_descriptor ||
         t == SL::VObjectType::paEdge_Edge ||
         t == SL::VObjectType::paEdge_Posedge ||
         t == SL::VObjectType::paEdge_Negedge;
}

void CollectStringConsts(const SL::FileContent* fc, SL::NodeId node,
                         std::vector<SL::NodeId>& out) {
  if (node == SL::InvalidNodeId) {
    return;
  }
  if (fc->Type(node) == SL::VObjectType::slStringConst) {
    out.push_back(node);
    return;
  }
  for (auto c = fc->Child(node); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    CollectStringConsts(fc, c, out);
  }
}

SL::NodeId FindEnclosingEventControl(const SL::FileContent* fc,
                                     SL::NodeId node) {
  auto p = fc->Parent(node);
  while (p != SL::InvalidNodeId) {
    if (fc->Type(p) == SL::VObjectType::paEvent_control) {
      return p;
    }
    p = fc->Parent(p);
  }
  return SL::InvalidNodeId;
}

SL::NodeId FindEventControl(const SL::FileContent* fc, SL::NodeId node) {
  if (node == SL::InvalidNodeId) {
    return SL::InvalidNodeId;
  }
  if (fc->Type(node) == SL::VObjectType::paEvent_control) {
    return node;
  }
  for (auto c = fc->Child(node); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    auto r = FindEventControl(fc, c);
    if (r != SL::InvalidNodeId) {
      return r;
    }
  }
  return SL::InvalidNodeId;
}

bool IsEdgeSignal(const SL::FileContent* fc, SL::NodeId sigNode) {
  auto p = sigNode;
  while (p != SL::InvalidNodeId) {
    if (IsEdgeKeyword(fc->Type(p))) {
      return true;
    }
    for (auto c = fc->Child(p); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
      if (IsEdgeKeyword(fc->Type(c))) {
        return true;
      }
    }
    if (fc->Type(p) == SL::VObjectType::paEvent_control) {
      return false;
    }
    p = fc->Parent(p);
  }
  return false;
}

}  // namespace

void CheckProcessNotSensitiveToSignal(const SURELOG::FileContent* fileContent,
                                      SURELOG::ErrorContainer* errors,
                                      SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  auto root = fileContent->getRootNode();
  for (auto always :
       fileContent->sl_collect_all(root, SL::VObjectType::paAlways_construct)) {
    auto eventCtrl = FindEventControl(fileContent, always);
    if (eventCtrl == SL::InvalidNodeId) {
      continue;
    }

    std::vector<SL::NodeId> sensStrings;
    CollectStringConsts(fileContent, eventCtrl, sensStrings);
    if (sensStrings.empty()) {
      continue;
    }

    std::vector<SL::NodeId> allStrings;
    CollectStringConsts(fileContent, always, allStrings);

    std::unordered_set<std::string> bodyNames;
    for (auto s : allStrings) {
      if (FindEnclosingEventControl(fileContent, s) == eventCtrl) {
        continue;
      }
      bodyNames.insert(std::string(fileContent->SymName(s)));
    }

    std::unordered_set<std::string> reported;
    for (auto sig : sensStrings) {
      if (IsEdgeSignal(fileContent, sig)) {
        continue;
      }
      std::string name = std::string(fileContent->SymName(sig));
      if (name.empty() || name == "@@BAD_SYMBOL@@") {
        continue;
      }
      if (reported.count(name) > 0) {
        continue;
      }
      if (bodyNames.count(name) > 0) {
        continue;
      }
      reported.insert(name);
      ReportError(fileContent, sig, name,
                  verihogg_lint::LINT_PROCESS_NOT_SENSITIVE_TO_SIGNAL, errors,
                  symbols);
    }
  }
}
