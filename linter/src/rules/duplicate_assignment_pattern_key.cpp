#include "rules/duplicate_assignment_pattern_key.h"

#include <Surelog/Expression/ExprBuilder.h>
#include <Surelog/Expression/Value.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using KeySignature = std::vector<std::pair<SL::VObjectType, std::string>>;

void AppendKeySignature(const SL::FileContent* fileContent, SL::NodeId node,
                        KeySignature& signature) {
  signature.emplace_back(fileContent->Type(node), fileContent->SymName(node));
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    AppendKeySignature(fileContent, child, signature);
  }
  signature.emplace_back(SL::VObjectType::slNoType, "");
}

auto GetKeySignature(const SL::FileContent* fileContent, SL::NodeId keyNode,
                     SL::ExprBuilder& expressions) -> KeySignature {
  const auto kKey = fileContent->Child(keyNode);
  // Fold only name-free constant expressions: no guessed name resolution.
  if (fileContent->Type(kKey) == SL::VObjectType::paConstant_expression &&
      fileContent->sl_collect_all(kKey, SL::VObjectType::slStringConst)
          .empty()) {
    auto* value = expressions.evalExpr(fileContent, kKey, nullptr, true);
    KeySignature numericSignature;
    if (value != nullptr && value->isValid() &&
        value->getSize() <= std::numeric_limits<uint64_t>::digits &&
        value->getType() != SL::Value::Type::Double &&
        value->getType() != SL::Value::Type::String) {
      numericSignature.emplace_back(SL::VObjectType::paConstant_expression,
                                    value->isNegative()
                                        ? std::to_string(value->getValueL())
                                        : std::to_string(value->getValueUL()));
    }
    if (value != nullptr) {
      expressions.deleteValue(value);
    }
    if (!numericSignature.empty()) {
      return numericSignature;
    }
  }
  KeySignature signature;
  AppendKeySignature(fileContent, kKey, signature);
  return signature;
}
}  // namespace

void CheckDuplicateAssignmentPatternKey(const SL::FileContent* fileContent,
                                        SL::ErrorContainer* errors,
                                        SL::SymbolTable* symbols) {
  if (fileContent == nullptr || errors == nullptr || symbols == nullptr ||
      !fileContent->getRootNode()) {
    return;
  }
  SL::ExprBuilder expressions;
  expressions.seterrorReporting(errors, symbols);
  for (const auto assignmentPatternNode : fileContent->sl_collect_all(
           fileContent->getRootNode(), SL::VObjectType::paAssignment_pattern)) {
    std::set<KeySignature> seenKeys;
    // Only direct children belong to this pattern; nested patterns are
    // checked separately by the outer traversal.
    for (auto patternKey = fileContent->Child(assignmentPatternNode);
         patternKey; patternKey = fileContent->Sibling(patternKey)) {
      const auto kType = fileContent->Type(patternKey);
      if ((kType != SL::VObjectType::paStructure_pattern_key &&
           kType != SL::VObjectType::paArray_pattern_key) ||
          !fileContent->Child(patternKey)) {
        continue;
      }
      if (!seenKeys
               .insert(GetKeySignature(fileContent, patternKey, expressions))
               .second) {
        ReportError(fileContent, patternKey, "",
                    verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY,
                    errors, symbols);
      }
    }
  }
}
