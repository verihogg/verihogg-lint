#include "rules/self_assignment.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <map>
#include <span>
#include <string_view>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
struct ReferenceComponent {
  SL::VObjectType type;
  std::string_view spelling;
  SL::NodeId declaration;

  auto operator==(const ReferenceComponent& other) const -> bool {
    if (type != other.type || declaration != other.declaration) {
      return false;
    }
    if (spelling == other.spelling) {
      return true;
    }
    if (type != SL::VObjectType::slIntConst ||
        spelling.size() != other.spelling.size()) {
      return false;
    }
    const auto base = spelling.find_first_of("bB");
    if (base == std::string_view::npos) {
      return false;
    }
    const auto prefix = spelling.substr(0, base);
    const auto otherBase = other.spelling.at(base);
    // The marker follows an apostrophe or an explicit sign marker.
    return (prefix.ends_with('\'') || prefix.ends_with("'s") ||
            prefix.ends_with("'S")) &&
           (otherBase == 'b' || otherBase == 'B') &&
           prefix == other.spelling.substr(0, base) &&
           spelling.substr(base + 1) == other.spelling.substr(base + 1);
  }
};
using ReferencePath = std::vector<ReferenceComponent>;
using ScopeDeclarations = std::map<SL::NodeId, std::vector<SL::NodeId>>;

// Walk lexical scopes whose simple value declarations can be identified in AST.
// Class member/inheritance lookup remains outside this structural check.
auto FindIndexScope(const SL::FileContent* fileContent, SL::NodeId node)
    -> SL::NodeId {
  for (auto parent = fileContent->Parent(node); parent;
       parent = fileContent->Parent(parent)) {
    switch (fileContent->Type(parent)) {
      case SL::VObjectType::paSeq_block:
      case SL::VObjectType::paPar_block:
      case SL::VObjectType::paModule_declaration:
      case SL::VObjectType::paInterface_declaration:
      case SL::VObjectType::paProgram_declaration:
      case SL::VObjectType::paFunction_declaration:
      case SL::VObjectType::paTask_declaration:
      case SL::VObjectType::paGenerate_begin_end_block:
      case SL::VObjectType::paLoop_generate_construct:
        return parent;
      case SL::VObjectType::paLoop_statement:
        if (const auto keyword = fileContent->Type(fileContent->Child(parent));
            keyword == SL::VObjectType::paFOR ||
            keyword == SL::VObjectType::paFOREACH) {
          return parent;
        }
        break;  // Other procedural loops introduce no index declarations.
      case SL::VObjectType::paClass_declaration:
      case SL::VObjectType::paPackage_declaration:
        return SL::InvalidNodeId;
      default:
        break;
    }
  }
  return SL::InvalidNodeId;
}

auto FindDirectName(const SL::FileContent* fileContent, SL::NodeId parent,
                    std::string_view name) -> SL::NodeId {
  for (auto child = fileContent->Child(parent); child;
       child = fileContent->Sibling(child)) {
    if (fileContent->Type(child) == SL::VObjectType::slStringConst &&
        fileContent->SymName(child) == name) {
      return child;
    }
  }
  return SL::InvalidNodeId;
}

auto FindPortIndexDeclaration(const SL::FileContent* fileContent,
                              SL::NodeId scope, std::string_view name,
                              std::span<const SL::NodeId> declarations)
    -> SL::NodeId {
  using enum SL::VObjectType;
  const SL::VObjectTypeUnorderedSet portDeclarations = {
      paAnsi_port_declaration,
      paList_of_port_identifiers,
      paList_of_variable_identifiers,
      paList_of_variable_port_identifiers,
      paTf_port_item,
      paList_of_tf_variable_identifiers};
  for (const auto declaration : declarations) {
    if (!portDeclarations.contains(fileContent->Type(declaration))) {
      continue;
    }
    if (FindIndexScope(fileContent, declaration) != scope) {
      continue;
    }
    if (fileContent->Type(declaration) == paTf_port_item) {
      if (const auto identifier =
              FindDirectName(fileContent, declaration, name)) {
        return identifier;
      }
    } else if (fileContent->Type(declaration) == paAnsi_port_declaration) {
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
          kind != paInout_declaration && kind != paTf_port_declaration) {
        continue;
      }
      if (const auto identifier =
              FindDirectName(fileContent, declaration, name)) {
        return identifier;
      }
    }
  }
  return SL::InvalidNodeId;
}

auto HasNonValueIndexName(const SL::FileContent* fileContent, SL::NodeId scope,
                          std::string_view name,
                          std::span<const SL::NodeId> declarations) -> bool {
  using enum SL::VObjectType;
  for (const auto declaration : declarations) {
    const auto kind = fileContent->Type(declaration);
    if (kind != paFunction_body_declaration &&
        kind != paTask_body_declaration && kind != paFunction_prototype &&
        kind != paType_declaration) {
      continue;
    }
    const bool body =
        fileContent->Type(declaration) == paFunction_body_declaration ||
        fileContent->Type(declaration) == paTask_body_declaration;
    const auto owner = body ? fileContent->Parent(declaration) : declaration;
    if (FindIndexScope(fileContent, owner) != scope) {
      continue;
    }
    for (auto child = fileContent->Child(declaration); child;
         child = fileContent->Sibling(child)) {
      if (fileContent->Type(child) == slStringConst &&
          fileContent->SymName(child) == name) {
        return true;
      }
    }
  }
  return false;
}

auto FindLoopIndexDeclaration(const SL::FileContent* fileContent,
                              SL::NodeId scope, std::string_view name,
                              std::span<const SL::NodeId> declarations)
    -> SL::NodeId {
  for (const auto variables : declarations) {
    if (fileContent->Type(variables) != SL::VObjectType::paLoop_variables ||
        FindIndexScope(fileContent, variables) != scope) {
      continue;
    }
    if (const auto identifier = FindDirectName(fileContent, variables, name)) {
      return identifier;
    }
  }
  const auto initialization = fileContent->Sibling(fileContent->Child(scope));
  if (initialization && fileContent->Type(initialization) ==
                            SL::VObjectType::paFor_initialization) {
    for (auto declaration = fileContent->Child(initialization); declaration;
         declaration = fileContent->Sibling(declaration)) {
      if (fileContent->Type(declaration) !=
          SL::VObjectType::paFor_variable_declaration) {
        continue;
      }
      if (const auto identifier =
              FindDirectName(fileContent, declaration, name)) {
        return identifier;
      }
    }
  }
  return SL::InvalidNodeId;
}

auto FindStorageIndexDeclaration(const SL::FileContent* fileContent,
                                 SL::NodeId scope, std::string_view name,
                                 std::span<const SL::NodeId> declarations)
    -> SL::NodeId {
  for (const auto declaration : declarations) {
    if (fileContent->Type(declaration) !=
            SL::VObjectType::paVariable_declaration ||
        FindIndexScope(fileContent, declaration) != scope) {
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
        if (kVariableName && fileContent->SymName(kVariableName) == name) {
          return kVariableName;
        }
      }
    }
  }
  for (const auto declaration : declarations) {
    if (fileContent->Type(declaration) !=
        SL::VObjectType::paNet_decl_assignment) {
      continue;
    }
    const auto identifier = fileContent->Child(declaration);
    if (FindIndexScope(fileContent, declaration) == scope && identifier &&
        fileContent->Type(identifier) == SL::VObjectType::slStringConst &&
        fileContent->SymName(identifier) == name) {
      return identifier;
    }
  }
  return SL::InvalidNodeId;
}

auto FindIndexDeclaration(const SL::FileContent* fileContent, SL::NodeId node,
                          ScopeDeclarations& declarationsByScope)
    -> SL::NodeId {
  const auto kName = fileContent->SymName(node);
  using enum SL::VObjectType;
  static const SL::VObjectTypeUnorderedSet kDeclarationTypes = {
      paFunction_body_declaration,
      paTask_body_declaration,
      paFunction_prototype,
      paType_declaration,
      paLoop_variables,
      paParam_assignment,
      paEnum_name_declaration,
      paAnsi_port_declaration,
      paList_of_port_identifiers,
      paList_of_variable_identifiers,
      paList_of_variable_port_identifiers,
      paTf_port_item,
      paList_of_tf_variable_identifiers,
      paVariable_declaration,
      paNet_decl_assignment};
  for (auto scope = FindIndexScope(fileContent, node); scope;
       scope = FindIndexScope(fileContent, scope)) {
    auto [entry, inserted] = declarationsByScope.try_emplace(scope);
    if (inserted) {
      entry->second = fileContent->sl_collect_all(scope, kDeclarationTypes);
    }
    const auto& declarations = entry->second;
    // A local function/type must not fall through to an outer value of the
    // same name. In particular, bare no-argument calls are not pure indices.
    if (HasNonValueIndexName(fileContent, scope, kName, declarations)) {
      return SL::InvalidNodeId;
    }
    if (fileContent->Type(scope) == SL::VObjectType::paLoop_statement) {
      if (const auto declaration = FindLoopIndexDeclaration(
              fileContent, scope, kName, declarations)) {
        return declaration;
      }
      // Assignment-only initializations introduce no names in the loop scope.
      continue;
    }
    if (fileContent->Type(scope) ==
        SL::VObjectType::paLoop_generate_construct) {
      const auto initialization = fileContent->Child(scope);
      const auto identifier = fileContent->Child(initialization);
      if (fileContent->Type(initialization) ==
              SL::VObjectType::paGenvar_initialization &&
          fileContent->SymName(identifier) == kName) {
        return identifier;
      }
    }
    for (const auto declaration : declarations) {
      const auto kind = fileContent->Type(declaration);
      if (kind != paParam_assignment && kind != paEnum_name_declaration) {
        continue;
      }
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
    if (const auto port =
            FindPortIndexDeclaration(fileContent, scope, kName, declarations)) {
      return port;
    }
    if (const auto declaration = FindStorageIndexDeclaration(
            fileContent, scope, kName, declarations)) {
      return declaration;
    }
  }
  return SL::InvalidNodeId;
}

auto ReferenceType(SL::VObjectType type) -> SL::VObjectType {
  using enum SL::VObjectType;
  // Continuous and procedural lvalues use different wrappers for the same
  // reference. Normalize equivalent wrappers, retaining selector boundaries.
  switch (type) {
    case paNet_lvalue:
      return paVariable_lvalue;
    case paConstant_select:
      return paSelect;
    case paConstant_bit_select:
      return paBit_select;
    case paConstant_part_select_range:
      return paPart_select_range;
    case paConstant_indexed_range:
      return paIndexed_range;
    // One-bit binary literals encode the value in the token type.
    case paNumber_1TickB0:
      return paNumber_1Tickb0;
    case paNumber_1TickB1:
      return paNumber_1Tickb1;
    default:
      return type;
  }
}

// Accept only direct references and side-effect-free, simple selectors.
// Wrapper nodes differ between lvalues and expressions; index boundaries
// matter.
auto AppendReference(const SL::FileContent* fileContent, SL::NodeId node,
                     ReferencePath& path,
                     ScopeDeclarations& declarationsByScope,
                     bool insideIndex = false) -> bool {
  const auto kType = ReferenceType(fileContent->Type(node));
  if (kType == SL::VObjectType::paVariable_lvalue) {
    const auto kBase = fileContent->Child(node);
    if (!kBase || fileContent->Type(kBase) !=
                      SL::VObjectType::paPs_or_hierarchical_identifier) {
      return false;
    }
  }
  if (kType == SL::VObjectType::paNumber_1Tickb0 ||
      kType == SL::VObjectType::paNumber_1Tickb1) {
    path.emplace_back(kType, "", SL::InvalidNodeId);
    return true;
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
      declaration =
          FindIndexDeclaration(fileContent, node, declarationsByScope);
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
    if (!AppendReference(fileContent, child, path, declarationsByScope,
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
      SL::VObjectType::paNonblocking_assignment,
      SL::VObjectType::paNet_assignment,
      SL::VObjectType::paVariable_assignment};
  // Node IDs are file-local. Keep the cache scoped to this check.
  ScopeDeclarations declarationsByScope;
  for (const auto kAssignmentNode : fileContent->sl_collect_all(
           fileContent->getRootNode(), assignmentTypes)) {
    const auto kKind = fileContent->Type(kAssignmentNode);
    if (kKind == SL::VObjectType::paNet_assignment ||
        kKind == SL::VObjectType::paVariable_assignment) {
      const auto list = fileContent->Parent(kAssignmentNode);
      const auto owner = fileContent->Parent(list);
      // Exclude procedural assign/force and continuous delays/drive strengths;
      // their effects are not established by reference equality alone.
      if (fileContent->Type(owner) != SL::VObjectType::paContinuous_assign ||
          fileContent->Child(owner) != list) {
        continue;
      }
    }
    const auto kLeftExpression = fileContent->Child(kAssignmentNode);
    if (!kLeftExpression || ReferenceType(fileContent->Type(kLeftExpression)) !=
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
    if (AppendReference(fileContent, kLeftExpression, leftPath,
                        declarationsByScope) &&
        AppendReference(fileContent, rightExpression, rightPath,
                        declarationsByScope) &&
        !leftPath.empty() && leftPath == rightPath) {
      ReportError(fileContent, kAssignmentNode, "",
                  verihogg_lint::LINT_SELF_ASSIGNMENT, errors, symbols);
    }
  }
}
