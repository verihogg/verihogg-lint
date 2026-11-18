#include "rules/self_assignment.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <string_view>
#include <tuple>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using ReferencePath =
    std::vector<std::tuple<SL::VObjectType, std::string_view, SL::NodeId>>;

// Limit index lookup to sequential blocks, for loops and their module.
// Other scopes require bindings that are not available on these syntax nodes.
auto FindIndexScope(const SL::FileContent* fileContent, SL::NodeId node)
    -> SL::NodeId {
  for (auto parent = fileContent->Parent(node); parent;
       parent = fileContent->Parent(parent)) {
    switch (fileContent->Type(parent)) {
      case SL::VObjectType::paSeq_block:
      case SL::VObjectType::paModule_declaration:
        return parent;
      case SL::VObjectType::paLoop_statement:
        return fileContent->Type(fileContent->Child(parent)) ==
                       SL::VObjectType::paFOR
                   ? parent
                   : SL::InvalidNodeId;
      case SL::VObjectType::paFunction_declaration:
      case SL::VObjectType::paTask_declaration:
      case SL::VObjectType::paClass_declaration:
      case SL::VObjectType::paPar_block:
      case SL::VObjectType::paGenerate_region:
      case SL::VObjectType::paGenerate_begin_end_block:
      case SL::VObjectType::paInterface_declaration:
      case SL::VObjectType::paProgram_declaration:
        return SL::InvalidNodeId;
      default:
        break;
    }
  }
  return SL::InvalidNodeId;
}

auto FindPortIndexDeclaration(const SL::FileContent* fileContent,
                              SL::NodeId scope, std::string_view name)
    -> SL::NodeId {
  using enum SL::VObjectType;
  if (fileContent->Type(scope) != paModule_declaration) {
    return SL::InvalidNodeId;
  }
  const SL::VObjectTypeUnorderedSet portDeclarations = {
      paAnsi_port_declaration, paList_of_port_identifiers,
      paList_of_variable_identifiers, paList_of_variable_port_identifiers};
  for (const auto declaration :
       fileContent->sl_collect_all(scope, portDeclarations)) {
    if (FindIndexScope(fileContent, declaration) != scope) {
      continue;
    }
    if (fileContent->Type(declaration) == paAnsi_port_declaration) {
      const auto header = fileContent->Child(declaration);
      if (!header || (fileContent->Type(header) != paNet_port_header &&
                      fileContent->Type(header) != paVariable_port_header)) {
        continue;
      }
      const auto identifier = fileContent->Sibling(header);
      if (identifier && fileContent->Type(identifier) == slStringConst &&
          fileContent->SymName(identifier) == name) {
        return identifier;
      }
    } else {
      const auto owner = fileContent->Parent(declaration);
      const auto kind = fileContent->Type(owner);
      if (kind != paInput_declaration && kind != paOutput_declaration &&
          kind != paInout_declaration) {
        continue;
      }
      for (auto identifier = fileContent->Child(declaration); identifier;
           identifier = fileContent->Sibling(identifier)) {
        if (fileContent->Type(identifier) == slStringConst &&
            fileContent->SymName(identifier) == name) {
          return identifier;
        }
      }
    }
  }
  return SL::InvalidNodeId;
}

auto FindIndexDeclaration(const SL::FileContent* fileContent, SL::NodeId node)
    -> SL::NodeId {
  const auto kName = fileContent->SymName(node);
  for (auto scope = FindIndexScope(fileContent, node); scope;
       scope = FindIndexScope(fileContent, scope)) {
    if (fileContent->Type(scope) == SL::VObjectType::paLoop_statement) {
      const auto initialization =
          fileContent->Sibling(fileContent->Child(scope));
      if (initialization && fileContent->Type(initialization) ==
                                SL::VObjectType::paFor_initialization) {
        for (auto declaration = fileContent->Child(initialization); declaration;
             declaration = fileContent->Sibling(declaration)) {
          if (fileContent->Type(declaration) !=
              SL::VObjectType::paFor_variable_declaration) {
            continue;
          }
          for (auto identifier = fileContent->Child(declaration); identifier;
               identifier = fileContent->Sibling(identifier)) {
            if (fileContent->Type(identifier) ==
                    SL::VObjectType::slStringConst &&
                fileContent->SymName(identifier) == kName) {
              return identifier;
            }
          }
        }
      }
      // Assignment-only initializations introduce no names in the loop scope.
      continue;
    }
    const SL::VObjectTypeUnorderedSet constants = {
        SL::VObjectType::paParam_assignment,
        SL::VObjectType::paEnum_name_declaration};
    for (const auto declaration :
         fileContent->sl_collect_all(scope, constants)) {
      const auto kDeclaredName = fileContent->Child(declaration);
      if (FindIndexScope(fileContent, declaration) == scope && kDeclaredName &&
          fileContent->SymName(kDeclaredName) == kName) {
        // Type parameters use Param_assignment too, but are not index values.
        const auto owner =
            fileContent->Parent(fileContent->Parent(declaration));
        const auto keyword = fileContent->Child(owner);
        return keyword && fileContent->Type(keyword) == SL::VObjectType::paTYPE
                   ? SL::InvalidNodeId
                   : kDeclaredName;
      }
    }
    if (const auto port = FindPortIndexDeclaration(fileContent, scope, kName)) {
      return port;
    }
    for (const auto declaration : fileContent->sl_collect_all(
             scope, SL::VObjectType::paVariable_declaration)) {
      if (FindIndexScope(fileContent, declaration) != scope) {
        continue;
      }
      bool isDirectDeclaration = true;
      for (auto parent = fileContent->Parent(declaration); parent != scope;
           parent = fileContent->Parent(parent)) {
        switch (fileContent->Type(parent)) {
          case SL::VObjectType::paData_declaration:
          case SL::VObjectType::paBlock_item_declaration:
          case SL::VObjectType::paPackage_or_generate_item_declaration:
          case SL::VObjectType::paModule_or_generate_item_declaration:
          case SL::VObjectType::paModule_common_item:
          case SL::VObjectType::paModule_or_generate_item:
          case SL::VObjectType::paNon_port_module_item:
            continue;
          default:
            isDirectDeclaration = false;
        }
        break;
      }
      if (!isDirectDeclaration) {
        continue;
      }
      for (auto child = fileContent->Child(declaration); child;
           child = fileContent->Sibling(child)) {
        if (fileContent->Type(child) !=
            SL::VObjectType::paList_of_variable_decl_assignments) {
          continue;
        }
        for (auto variable = fileContent->Child(child); variable;
             variable = fileContent->Sibling(variable)) {
          const auto kVariableName = fileContent->Child(variable);
          if (kVariableName && fileContent->SymName(kVariableName) == kName) {
            return kVariableName;
          }
        }
      }
    }
  }
  return SL::InvalidNodeId;
}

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
    auto declaration = SL::InvalidNodeId;
    if (insideIndex && kType == SL::VObjectType::slStringConst) {
      // A bare name may also be a no-argument function call. Require a
      // visible value declaration and compare its identity, not just text.
      if (fileContent->Type(fileContent->Parent(node)) !=
          SL::VObjectType::paPrimary_literal) {
        return false;
      }
      declaration = FindIndexDeclaration(fileContent, node);
      if (!declaration) {
        return false;
      }
    }
    path.emplace_back(kType, fileContent->SymName(node), declaration);
    return true;
  }
  switch (kType) {
    case SL::VObjectType::paVariable_lvalue:
    case SL::VObjectType::paPs_or_hierarchical_identifier:
    case SL::VObjectType::paHierarchical_identifier:
    case SL::VObjectType::paExpression:
    case SL::VObjectType::paConstant_expression:
    case SL::VObjectType::paPrimary:
    case SL::VObjectType::paConstant_primary:
    case SL::VObjectType::paPrimary_literal:
    case SL::VObjectType::paComplex_func_call:
    case SL::VObjectType::paSelect:
    case SL::VObjectType::paBit_select:
    case SL::VObjectType::paPart_select_range:
    case SL::VObjectType::paConstant_range:
    case SL::VObjectType::paIndexed_range:
      break;
    case SL::VObjectType::paIncPartSelectOp:
    case SL::VObjectType::paDecPartSelectOp:
      path.emplace_back(kType, "", SL::InvalidNodeId);
      return true;
    default:
      return false;
  }
  // Preserve range boundaries and distinguish [left:right], [base+:width]
  // and [base-:width], while applying the same purity checks to their bounds.
  const bool kIsRange = kType == SL::VObjectType::paPart_select_range ||
                        kType == SL::VObjectType::paConstant_range ||
                        kType == SL::VObjectType::paIndexed_range;
  if (kIsRange) {
    path.emplace_back(kType, "[", SL::InvalidNodeId);
  }
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    // An index before a member name is a direct constant-expression child,
    // whereas trailing indices are children of Bit_select.
    const bool kIsIndex =
        kType == SL::VObjectType::paBit_select ||
        ((kType == SL::VObjectType::paHierarchical_identifier ||
          kType == SL::VObjectType::paComplex_func_call) &&
         fileContent->Type(child) == SL::VObjectType::paConstant_expression);
    if (kIsIndex) {
      path.emplace_back(SL::VObjectType::paBit_select, "[", SL::InvalidNodeId);
    }
    if (!AppendReference(fileContent, child, path,
                         insideIndex || kIsIndex || kIsRange)) {
      return false;
    }
    if (kIsIndex) {
      path.emplace_back(SL::VObjectType::paBit_select, "]", SL::InvalidNodeId);
    }
  }
  if (kIsRange) {
    path.emplace_back(kType, "]", SL::InvalidNodeId);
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
