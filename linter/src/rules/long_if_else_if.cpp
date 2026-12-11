#include "rules/long_if_else_if.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace {

namespace SL = SURELOG;

constexpr int kMaxChainSize = 3;
constexpr int kMaxDescentDepth = 5;
constexpr SL::VObjectType kIfStmt = SL::VObjectType::paConditional_statement;

SL::NodeId GetElseBranch(const SL::FileContent* fc, SL::NodeId ifNode) {
  SL::NodeId prev = SL::InvalidNodeId;
  SL::NodeId last = SL::InvalidNodeId;
  for (auto c = fc->Child(ifNode); c != SL::InvalidNodeId; c = fc->Sibling(c)) {
    prev = last;
    last = c;
  }
  if (prev == SL::InvalidNodeId ||
      fc->Type(prev) != SL::VObjectType::paStatement_or_null ||
      fc->Type(last) != SL::VObjectType::paStatement_or_null) {
    return SL::InvalidNodeId;
  }
  return last;
}

bool IsNestedElseIf(const SL::FileContent* fc, SL::NodeId node) {
  SL::NodeId prev = node;
  SL::NodeId cur = fc->Parent(node);
  for (int i = 0; i < kMaxDescentDepth; ++i) {
    if (cur == SL::InvalidNodeId) {
      return false;
    }
    if (fc->Type(cur) == kIfStmt) {
      auto elseBranch = GetElseBranch(fc, cur);
      return elseBranch != SL::InvalidNodeId && prev == elseBranch;
    }
    prev = cur;
    cur = fc->Parent(cur);
  }
  return false;
}

SL::NodeId FindElseIfBranch(const SL::FileContent* fc, SL::NodeId ifNode) {
  auto elseBranch = GetElseBranch(fc, ifNode);
  if (elseBranch == SL::InvalidNodeId) {
    return SL::InvalidNodeId;
  }
  SL::NodeId cur = fc->Child(elseBranch);
  for (int i = 0; i < kMaxDescentDepth; ++i) {
    if (cur == SL::InvalidNodeId) {
      return SL::InvalidNodeId;
    }
    if (fc->Type(cur) == kIfStmt) {
      return cur;
    }
    cur = fc->Child(cur);
  }
  return SL::InvalidNodeId;
}

int CountChain(const SL::FileContent* fc, SL::NodeId ifNode) {
  int count = 1;
  auto elseIf = FindElseIfBranch(fc, ifNode);
  if (elseIf != SL::InvalidNodeId) {
    count += CountChain(fc, elseIf);
  }
  return count;
}

}  // namespace

void CheckLongIfElseIf(const SURELOG::FileContent* fileContent,
                       SURELOG::ErrorContainer* errors,
                       SURELOG::SymbolTable* symbols) {
  if (fileContent == nullptr) {
    return;
  }

  auto root = fileContent->getRootNode();
  for (auto ifNode : fileContent->sl_collect_all(root, kIfStmt)) {
    if (IsNestedElseIf(fileContent, ifNode)) {
      continue;
    }
    if (CountChain(fileContent, ifNode) > kMaxChainSize) {
      ReportError(fileContent, ifNode, "if",
                  verihogg_lint::LINT_LONG_IF_ELSE_IF, errors, symbols);
    }
  }
}
