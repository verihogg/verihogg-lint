#include "rules/single_element_concatenation.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <array>
#include <cctype>
#include <string>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

constexpr int kSingleElementCount = 1;

bool IsExprChild(const SL::FileContent* fc, SL::NodeId node) {
  const auto t = fc->Type(node);
  if (t == SL::VObjectType::paOPEN_CURLY ||
      t == SL::VObjectType::paCLOSE_CURLY) {
    return false;
  }
  if (fc->Child(node) != SL::InvalidNodeId) {
    return true;
  }
  const std::string sym = std::string(fc->SymName(node));
  if (sym == "@@BAD_SYMBOL@@") {
    return false;
  }
  for (char c : sym) {
    if (std::isalnum(static_cast<unsigned char>(c)) != 0) {
      return true;
    }
  }
  return false;
}

int CountExprChildren(const SL::FileContent* fc, SL::NodeId node) {
  int count = 0;
  for (auto c = fc->Child(node); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    if (IsExprChild(fc, c)) {
      ++count;
    }
  }
  return count;
}

bool IsInInsideExpression(const SL::FileContent* fc, SL::NodeId node) {
  auto p = fc->Parent(node);
  while (p != SL::InvalidNodeId) {
    auto gp = fc->Parent(p);
    if (gp != SL::InvalidNodeId) {
      for (auto s = fc->Child(gp); s != SL::InvalidNodeId; s = fc->Sibling(s)) {
        if (fc->Type(s) == SL::VObjectType::paINSIDE) {
          return true;
        }
      }
    }
    p = gp;
  }
  return false;
}

bool IsInReplicationContext(const SL::FileContent* fc, SL::NodeId node) {
  auto p = fc->Parent(node);
  while (p != SL::InvalidNodeId) {
    const auto t = fc->Type(p);
    if (t == SL::VObjectType::paMultiple_concatenation ||
        t == SL::VObjectType::paConstant_multiple_concatenation ||
        t == SL::VObjectType::paModule_path_multiple_concatenation) {
      return true;
    }
    p = fc->Parent(p);
  }
  return false;
}

}  // namespace

void CheckSingleElementConcatenation(const SURELOG::FileContent* fileContent,
                                     SURELOG::ErrorContainer* errors,
                                     SL::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  auto root = fileContent->getRootNode();
  const std::array<SL::VObjectType, 2> concat_types = {
      SL::VObjectType::paConcatenation,
      SL::VObjectType::paConstant_concatenation};
  for (auto type : concat_types) {
    for (auto concat : fileContent->sl_collect_all(root, type)) {
      if (IsInInsideExpression(fileContent, concat)) {
        continue;
      }
      if (IsInReplicationContext(fileContent, concat)) {
        continue;
      }
      if (CountExprChildren(fileContent, concat) == kSingleElementCount) {
        ReportError(fileContent, concat, "{...}",
                    verihogg_lint::LINT_SINGLE_ELEMENT_CONCATENATION, errors,
                    symbols);
      }
    }
  }
}
