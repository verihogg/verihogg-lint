#include "duplicate_assignment_pattern_key_resolution.h"

#include <Surelog/Design/FileContent.h>
#include <Surelog/Library/Library.h>
#include <Surelog/Package/Package.h>
#include <Surelog/Testbench/TypeDef.h>

#include <algorithm>
#include <array>
#include <ranges>
#include <string>
#include <utility>

namespace ln0813::detail {

auto AnsiPortName(const SL::FileContent* file, SL::NodeId port) -> SL::NodeId {
  using enum SL::VObjectType;
  const auto header = file->Child(port);
  const auto name = header ? file->Sibling(header) : SL::NodeId{};
  return header &&
                 (file->Type(header) == paNet_port_header ||
                  file->Type(header) == paVariable_port_header) &&
                 name && file->Type(name) == slStringConst
             ? name
             : SL::NodeId{};
}

auto IsPortName(const SL::FileContent* file, SL::NodeId name) -> bool {
  using enum SL::VObjectType;
  if (!name || file->Type(name) != slStringConst) {
    return false;
  }
  const auto parent = file->Parent(name);
  return parent && ((file->Type(parent) == paAnsi_port_declaration &&
                     AnsiPortName(file, parent) == name) ||
                    file->Type(parent) == paList_of_port_identifiers ||
                    file->Type(parent) == paList_of_variable_port_identifiers);
}

namespace {
auto PortTypeNode(const SL::FileContent* file, SL::NodeId name) -> SL::NodeId {
  using enum SL::VObjectType;
  const auto declaration = file->Parent(name);
  if (file->Type(declaration) != paAnsi_port_declaration) {
    const auto owner = file->Parent(declaration);
    const auto types =
        file->sl_collect_all(file->Child(owner), paData_type_or_implicit);
    return types.size() == 1 ? types.front() : SL::NodeId{};
  }
  SL::NodeId inheritedType;
  const auto ports = file->Parent(declaration);
  for (auto port = file->Child(ports); port; port = file->Sibling(port)) {
    const auto header = file->Child(port);
    if (!AnsiPortName(file, port)) {
      inheritedType = {};
    } else {
      const auto types = file->sl_collect_all(header, paData_type_or_implicit);
      const auto type = types.size() == 1 ? types.front() : SL::NodeId{};
      const auto headerChild = file->Child(header);
      // A comma-only port has an empty net header even after a var port.
      // Explicit direction/net/var/type syntax starts a new header instead.
      const bool inherits =
          type && !file->Child(type) &&
          file->Type(header) == paNet_port_header && headerChild &&
          file->Type(headerChild) == paNet_port_type &&
          !file->Sibling(headerChild) && file->Child(headerChild) == type &&
          !file->Sibling(type);
      if (!inherits) {
        inheritedType = type;
      }
    }
    if (port == declaration) {
      return inheritedType;
    }
  }
  return {};
}

auto PackedDimensions(const SL::FileContent* file, SL::NodeId modifier,
                      IntegralTypeInfo result, const LocalValues& values,
                      const PackageLookup& packages)
    -> std::optional<IntegralTypeInfo> {
  using enum SL::VObjectType;
  for (; modifier; modifier = file->Sibling(modifier)) {
    if (file->Type(modifier) != paPacked_dimension) {
      return {};
    }
    const auto range = file->Child(modifier);
    if (!range || file->Type(range) != paConstant_range) {
      return {};
    }
    const auto left = file->Child(range);
    const auto right = left ? file->Sibling(left) : SL::NodeId{};
    const auto leftValue = EvaluateIntegral(file, left, values, 0, packages);
    const auto rightValue = EvaluateIntegral(file, right, values, 0, packages);
    const auto first = leftValue ? SmallInteger(*leftValue) : std::nullopt;
    const auto last = rightValue ? SmallInteger(*rightValue) : std::nullopt;
    if (!first || !last) {
      return {};
    }
    const auto dimensionWidth =
        static_cast<size_t>(std::max(*first, *last) - std::min(*first, *last)) +
        1;
    if (dimensionWidth > kMaximumWidth / result.width) {
      return {};
    }
    result.width *= dimensionWidth;
    result.rightBound = *last;
    result.ascending = *first < *last;
    ++result.dimensions;
  }
  return result;
}

auto IntegralType(const SL::FileContent* file, SL::NodeId type,
                  const LocalValues& values, const PackageLookup& packages)
    -> std::optional<IntegralTypeInfo> {
  using enum SL::VObjectType;
  if (!type) {
    return {};
  }
  if (file->Type(type) == paData_type_or_implicit) {
    auto child = file->Child(type);
    if (!child) {
      return {};
    }
    if (file->Type(child) == paData_type) {
      type = child;
    } else {
      bool isSigned = false;
      if (file->Type(child) == paSigning_Signed ||
          file->Type(child) == paSigning_Unsigned) {
        isSigned = file->Type(child) == paSigning_Signed;
        child = file->Sibling(child);
      }
      if (!child) {
        // A sign-only declaration derives its width from the initializer.
        return IntegralTypeInfo{0, isSigned, 0, false, 1};
      }
      return PackedDimensions(file, child, {1, isSigned, 0}, values, packages);
    }
  }
  if (!type) {
    return {};
  }
  const bool wrapped = file->Type(type) == paData_type;
  const auto base = wrapped ? file->Child(type) : type;
  if (!base) {
    return {};
  }
  constexpr size_t kByteWidth = 8;
  constexpr size_t kShortWidth = 16;
  constexpr size_t kLongWidth = 64;
  size_t width = 1;
  bool isSigned = true;
  switch (file->Type(base)) {
    case paIntegerAtomType_Byte:
      width = kByteWidth;
      break;
    case paIntegerAtomType_Shortint:
      width = kShortWidth;
      break;
    case paIntegerAtomType_Int:
    case paIntegerAtomType_Integer:
      width = kMinimumUnsizedWidth;
      break;
    case paIntegerAtomType_LongInt:
      width = kLongWidth;
      break;
    case paIntegerAtomType_Time:
      width = kLongWidth;
      isSigned = false;
      break;
    case paIntVec_TypeBit:
    case paIntVec_TypeLogic:
    case paIntVec_TypeReg:
      isSigned = false;
      break;
    default:
      return {};
  }
  const bool atom = file->Type(base) != paIntVec_TypeBit &&
                    file->Type(base) != paIntVec_TypeLogic &&
                    file->Type(base) != paIntVec_TypeReg;
  auto modifier = wrapped ? file->Sibling(base) : SL::NodeId{};
  if (modifier && (file->Type(modifier) == paSigning_Signed ||
                   file->Type(modifier) == paSigning_Unsigned)) {
    isSigned = file->Type(modifier) == paSigning_Signed;
    modifier = file->Sibling(modifier);
  }
  IntegralTypeInfo result{width, isSigned, 0, false, atom ? size_t{1} : 0};
  return PackedDimensions(file, modifier, result, values, packages);
}

auto ReadIndexTypeReference(const SL::FileContent* file, SL::NodeId node)
    -> IndexTypeReference {
  using enum SL::VObjectType;
  while (node) {
    const auto type = file->Type(node);
    if (type == slStringConst) {
      return {{}, file->SymName(node)};
    }
    if (type == paPackage_scope || type == paClass_scope) {
      auto package = file->Child(node);
      if (type == paClass_scope && package &&
          file->Type(package) == paClass_type && !file->Sibling(package)) {
        package = file->Child(package);
      }
      const auto name = file->Sibling(node);
      if (!package || file->Type(package) != slStringConst ||
          file->Sibling(package) || !name ||
          file->Type(name) != slStringConst) {
        return {};
      }
      if (const auto select = file->Sibling(name)) {
        const auto bit = file->Child(select);
        if (file->Type(select) != paConstant_select || file->Sibling(select) ||
            !bit || file->Type(bit) != paConstant_bit_select ||
            file->Child(bit) || file->Sibling(bit)) {
          return {};
        }
      }
      return {file->SymName(package), file->SymName(name)};
    }
    switch (type) {
      case paData_type:
      case paData_type_or_implicit:
      case paCasting_type:
      case paSimple_type:
      case paPs_type_identifier:
      case paInteger_type:
      case paConstant_param_expression:
      case paConstant_mintypmax_expression:
      case paConstant_expression:
      case paConstant_primary:
      case paPrimary_literal:
        break;
      default:
        return {};
    }
    const auto child = file->Child(node);
    if (!child ||
        (file->Sibling(child) && file->Type(child) != paPackage_scope &&
         file->Type(child) != paClass_scope)) {
      return {};
    }
    node = child;
  }
  return {};
}

// Stop at scopes whose bindings are not represented by this lookup.
auto LexicalScope(const SL::FileContent* file, SL::NodeId child) -> SL::NodeId {
  using enum SL::VObjectType;
  if (file->Type(child) == paPackage_declaration) {
    return {};  // Compilation-unit declarations are not visible in packages.
  }
  for (auto node = file->Parent(child); node; node = file->Parent(node)) {
    switch (file->Type(node)) {
      case paSource_text:
      case paModule_declaration:
      case paPackage_declaration:
      case paSeq_block:
      case paPar_block:
        return node;
      case paFunction_declaration:
      case paTask_declaration:
      case paLoop_generate_construct:
      case paConditional_generate_construct:
      case paGenerate_region:
      case paGenerate_begin_end_block:
      case paClass_declaration:
      case paInterface_class_declaration:
      case paInterface_declaration:
      case paProgram_declaration:
      case paChecker_declaration:
        return {};
      case paLoop_statement:
        for (auto part = file->Child(node); part; part = file->Sibling(part)) {
          if (file->Type(part) == paFor_initialization ||
              file->Type(part) == paFOREACH ||
              file->Type(part) == paLoop_variables) {
            return {};
          }
        }
        break;
      default:
        break;
    }
  }
  return {};
}

constexpr std::array kScopedDeclarations{
    SL::VObjectType::paVariable_decl_assignment,
    SL::VObjectType::paNet_decl_assignment,
    SL::VObjectType::paEnum_name_declaration,
    SL::VObjectType::paType_declaration,
    SL::VObjectType::paParam_assignment,
    SL::VObjectType::paClass_declaration,
    SL::VObjectType::paInterface_class_declaration};

auto DeclarationName(const SL::FileContent* file, SL::NodeId declaration)
    -> SL::NodeId {
  using enum SL::VObjectType;
  auto name = file->Child(declaration);
  if (name && file->Type(declaration) == paType_declaration) {
    name = file->Sibling(name);
  } else if (file->Type(declaration) == paClass_declaration ||
             file->Type(declaration) == paInterface_class_declaration) {
    while (name && file->Type(name) != slStringConst) {
      name = file->Sibling(name);
    }
  }
  return name && file->Type(name) == SL::VObjectType::slStringConst
             ? name
             : SL::NodeId{};
}

auto IsTypeDeclaration(const SL::FileContent* file, SL::NodeId declaration)
    -> bool {
  using enum SL::VObjectType;
  const auto kind = file->Type(declaration);
  if (kind == paType_declaration || kind == paClass_declaration ||
      kind == paInterface_class_declaration) {
    return true;
  }
  // Short parameter-port declarations have no Param_assignment wrapper.
  // Their identifiers are direct children of List_of_type_assignments.
  if (kind == slStringConst) {
    const auto parent = file->Parent(declaration);
    return parent && file->Type(parent) == paList_of_type_assignments;
  }
  if (kind != paParam_assignment) {
    return false;
  }
  auto owner = file->Parent(declaration);
  while (owner && file->Type(owner) == paList_of_param_assignments) {
    owner = file->Parent(owner);
  }
  const auto keyword = owner ? file->Child(owner) : SL::NodeId{};
  return owner &&
         (file->Type(owner) == paParameter_declaration ||
          file->Type(owner) == paLocal_parameter_declaration) &&
         keyword && file->Type(keyword) == paTYPE;
}

auto ParameterOwner(const SL::FileContent* file, SL::NodeId declaration)
    -> SL::NodeId {
  const auto list = file->Parent(declaration);
  return list ? file->Parent(list) : SL::NodeId{};
}

auto IsLocalParameter(const SL::FileContent* file, SL::NodeId declaration)
    -> bool {
  using enum SL::VObjectType;
  const auto owner = ParameterOwner(file, declaration);
  if (!owner) {
    return false;
  }
  if (file->Type(owner) == paLocal_parameter_declaration) {
    return true;
  }
  if (file->Type(owner) == paParameter_declaration) {
    const auto parent = file->Parent(owner);
    if (parent && file->Type(parent) == paParameter_port_declaration) {
      return false;
    }
    const auto scope = LexicalScope(file, declaration);
    if (!scope) {
      return false;
    }
    if (file->Type(scope) != paModule_declaration) {
      return true;
    }
    // A parameter port list makes body parameters local, including #().
    const auto header = file->Child(scope);
    return header &&
           !file->sl_collect_all(header, paParameter_port_list).empty();
  }
  if (file->Type(owner) != paParameter_port_declaration) {
    return false;
  }
  bool local = false;
  const auto ports = file->Parent(owner);
  for (auto port = ports ? file->Child(ports) : SL::NodeId{}; port;
       port = file->Sibling(port)) {
    const auto child = file->Child(port);
    if (child && file->Type(child) == paLocal_parameter_declaration) {
      local = true;
    } else if (child && file->Type(child) == paParameter_declaration) {
      local = false;
    }
    if (port == owner) {
      return local;
    }
  }
  return false;
}

auto FindIndexPackage(std::span<const SL::FileContent* const> sourceFiles,
                      std::string_view name) -> const SL::Package* {
  const SL::Package* result = nullptr;
  for (const auto* file : sourceFiles) {
    if (file == nullptr) {
      continue;
    }
    for (const auto& [registeredName, package] :
         file->getPackageDefinitions()) {
      const auto* library = file->getLibrary();
      if (registeredName != name &&
          (library == nullptr ||
           registeredName !=
               std::string(library->getName()) + "@" + std::string(name))) {
        continue;
      }
      if (result != nullptr && result != package) {
        return nullptr;
      }
      result = package;
    }
  }
  return result;
}

auto ImportedName(const SL::FileContent* file, SL::NodeId import)
    -> std::optional<std::string_view> {
  const auto package = file->Child(import);
  const auto name = package ? file->Sibling(package) : SL::NodeId{};
  if (name && file->Type(name) == SL::VObjectType::slStringConst &&
      !file->Sibling(name)) {
    return file->SymName(name);
  }
  return {};
}

}  // namespace

Declarations::Declarations(std::span<const SL::FileContent* const> files)
    : files_(files) {
  using enum SL::VObjectType;
  for (const auto* file : files_) {
    if (!file || !file->getRootNode()) {
      continue;
    }
    // Source coordinates repeat across includes and macro expansions.
    // Preorder follows the expanded AST, so each occurrence has its own
    // logical declaration point even when its physical position is shared.
    std::vector<SL::NodeId> pending{file->getRootNode()};
    while (!pending.empty()) {
      const auto node = pending.back();
      pending.pop_back();
      order_.emplace(Site{file, node}, order_.size());
      if (const auto sibling = file->Sibling(node)) {
        pending.push_back(sibling);
      }
      if (const auto child = file->Child(node)) {
        pending.push_back(child);
      }
    }
    const auto atCompilationUnit = [file](SL::NodeId node) {
      // Only declaration wrappers may separate a unit item from Source_text.
      // An unsupported lexical scope is not the compilation-unit scope.
      for (auto parent = file->Parent(node); parent;
           parent = file->Parent(parent)) {
        switch (file->Type(parent)) {
          case paData_declaration:
          case paList_of_param_assignments:
          case paParameter_declaration:
          case paLocal_parameter_declaration:
          case paPackage_import_declaration:
          case paPackage_or_generate_item_declaration:
          case paPackage_item:
            break;
          case paDescription: {
            const auto source = file->Parent(parent);
            return source && file->Type(source) == paSource_text;
          }
          default:
            return false;
        }
      }
      return false;
    };
    for (const auto kind : {paClass_declaration, paInterface_class_declaration,
                            paType_declaration, paParam_assignment}) {
      for (const auto declaration :
           file->sl_collect_all(file->getRootNode(), kind)) {
        if (atCompilationUnit(declaration) &&
            IsTypeDeclaration(file, declaration)) {
          if (const auto name = DeclarationName(file, declaration)) {
            unitDeclarations_.emplace_back(file, name);
          }
        }
      }
    }
    for (const auto import :
         file->sl_collect_all(file->getRootNode(), paPackage_import_item)) {
      if (!atCompilationUnit(import)) {
        continue;
      }
      if (const auto name = ImportedName(file, import)) {
        unitDeclarations_.emplace_back(file,
                                       file->Sibling(file->Child(import)));
      } else {
        unitWildcardImports_.emplace_back(file, import);
      }
    }
    for (const auto package :
         file->sl_collect_all(file->getRootNode(), paPackage_declaration)) {
      const auto keyword = file->Child(package);
      const auto name = keyword ? file->Sibling(keyword) : SL::NodeId{};
      if (!name || file->Type(name) != slStringConst) {
        continue;
      }
      auto [entry, unique] =
          packageSites_.try_emplace(file->SymName(name), file, package);
      if (!unique) {
        entry->second = {};
      }
    }
  }
}

auto Declarations::Find(const SL::FileContent* file, SL::NodeId use,
                        std::string_view name) -> SL::NodeId {
  using enum SL::VObjectType;
  for (auto scope = LexicalScope(file, use); scope;
       scope = LexicalScope(file, scope)) {
    const auto& declarations = BindingsAt(file, scope, use);
    if (const auto entry = declarations.find(name);
        entry != declarations.end()) {
      return entry->second;
    }
    if (HasImport(file, scope, use, name) ||
        EnumMayHide(file, scope, name, use)) {
      return {};
    }
  }
  return {};
}

auto Declarations::ResolveType(const SL::FileContent* file, SL::NodeId node)
    -> std::optional<IntegralTypeInfo> {
  auto type = ResolveArrayType(file, node);
  return type.dimensions.empty() ? type.integral : std::nullopt;
}

auto Declarations::ResolveArrayType(const SL::FileContent* file,
                                    SL::NodeId node) -> ResolvedArrayType {
  using enum SL::VObjectType;
  ResolvedArrayType result;
  if (node && file->Type(node) == paData_type_or_implicit) {
    const auto child = file->Child(node);
    if (child && file->Type(child) == paData_type) {
      node = child;
    }
  }
  std::set<Site> visited;
  while (node && visited.emplace(file, node).second) {
    const auto reference = ReadIndexTypeReference(file, node);
    if (reference.name.empty()) {
      // A bare casting type may wrap a builtin integer atom.
      while (node && (file->Type(node) == paCasting_type ||
                      file->Type(node) == paSimple_type ||
                      file->Type(node) == paInteger_type)) {
        node = file->Child(node);
      }
      result.integral = IntegralType(file, node, ConstantsAt(file, node),
                                     PackageLookupAt(file, node));
      return result;
    }
    SL::NodeId declaration;
    if (reference.package.empty()) {
      declaration = Find(file, node, reference.name);
      if (!declaration) {
        const auto imported = ImportedType(file, node, reference.name);
        if (imported.first) {
          file = imported.first;
          declaration = imported.second;
        }
      }
    } else {
      if (!PackageIsVisible(file, node, reference.package)) {
        return result;
      }
      const auto* package = FindIndexPackage(files_, reference.package);
      const auto* alias =
          package ? package->getTypeDef(reference.name) : nullptr;
      if (alias && !alias->isForwardDeclaration() && alias->getFileContent() &&
          alias->getDefinitionNode()) {
        file = alias->getFileContent();
        declaration = file->Parent(file->Parent(alias->getDefinitionNode()));
      } else {
        const auto site = packageSites_.find(reference.package);
        if (site == packageSites_.end() || !site->second.first) {
          return result;
        }
        const auto [packageFile, scope] = site->second;
        const auto& bindings = InScope(packageFile, scope);
        const auto binding = bindings.find(reference.name);
        if (binding == bindings.end()) {
          return result;
        }
        file = packageFile;
        declaration = binding->second;
      }
    }
    if (!declaration) {
      return result;
    }
    if (file->Type(declaration) == paType_declaration) {
      node = file->Child(declaration);
      const auto name = node ? file->Sibling(node) : SL::NodeId{};
      if (!name || file->Type(node) != paData_type ||
          file->SymName(name) != reference.name) {
        return result;
      }
      for (auto dimension = file->Sibling(name); dimension;
           dimension = file->Sibling(dimension)) {
        if (file->Type(dimension) != paVariable_dimension) {
          return result;
        }
        result.dimensions.push_back({file, dimension});
      }
    } else if (IsTypeDeclaration(file, declaration) &&
               IsLocalParameter(file, declaration)) {
      const auto name = file->Type(declaration) == slStringConst
                            ? declaration
                            : DeclarationName(file, declaration);
      node = name ? file->Sibling(name) : SL::NodeId{};
      if (node && file->Type(node) == paConstant_param_expression) {
        const auto child = file->Child(node);
        node = child && !file->Sibling(child) ? child : SL::NodeId{};
      }
      if (!node || (file->Type(declaration) == slStringConst &&
                    file->Type(node) != paData_type)) {
        return result;
      }
    } else {
      // A replaceable type parameter has no single known default here.
      return result;
    }
  }
  return result;
}

auto Declarations::IsConstantReference(const SL::FileContent* file,
                                       SL::NodeId use,
                                       const IndexTypeReference& reference)
    -> bool {
  if (reference.package.empty()) {
    return ConstantsAt(file, use).contains(reference.name);
  }
  const auto* values = PackageLookupAt(file, use)(reference.package);
  return values && values->contains(reference.name);
}

auto Declarations::ConstantsAt(const SL::FileContent* file, SL::NodeId use)
    -> const LocalValues& {
  const auto scope = LexicalScope(file, use);
  return scope ? Values(file, scope, use) : empty_;
}

auto Declarations::Evaluate(const SL::FileContent* file, SL::NodeId node,
                            size_t width) -> std::optional<IntegralValue> {
  return EvaluateIntegral(file, node, ConstantsAt(file, node), width,
                          PackageLookupAt(file, node));
}

// This ordered relation compares two AST nodes in the same file.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
auto Declarations::Precedes(const SL::FileContent* file, SL::NodeId declaration,
                            SL::NodeId use) const -> bool {
  if (!use) {
    return true;  // A completed package exposes all of its own members.
  }
  const auto declared = order_.find({file, declaration});
  const auto used = order_.find({file, use});
  return declared != order_.end() && used != order_.end() &&
         declared->second < used->second;
}

auto Declarations::BindingsAt(const SL::FileContent* file, SL::NodeId scope,
                              SL::NodeId use) -> const Bindings& {
  const auto& all = InScope(file, scope);
  if (!use) {
    return all;
  }
  auto [entry, inserted] =
      visibleBindings_.try_emplace(LookupPoint{file, scope, use});
  if (inserted) {
    for (const auto& [name, declaration] : all) {
      const auto identifier = declaration && file->Type(declaration) !=
                                                 SL::VObjectType::slStringConst
                                  ? DeclarationName(file, declaration)
                                  : declaration;
      if (!declaration || Precedes(file, identifier, use)) {
        entry->second.emplace(name, declaration);
      }
    }
  }
  return entry->second;
}

auto Declarations::EnumMayHide(const SL::FileContent* file, SL::NodeId scope,
                               std::string_view name, SL::NodeId use) -> bool {
  return std::ranges::any_of(
      file->sl_collect_all(scope, SL::VObjectType::paEnum_name_declaration),
      [&](auto node) {
        if (LexicalScope(file, node) != scope ||
            !Precedes(file, file->Child(node), use)) {
          return false;
        }
        const auto prefix = file->SymName(file->Child(node));
        if (!name.starts_with(prefix) || name.size() == prefix.size()) {
          return false;
        }
        return std::ranges::all_of(name.substr(prefix.size()), [](char digit) {
          return digit >= '0' && digit <= '9';
        });
      });
}

auto Declarations::ImportMayBind(const SL::FileContent* file, SL::NodeId import,
                                 std::string_view name) -> bool {
  if (const auto imported = ImportedName(file, import)) {
    return *imported == name;
  }
  const auto package = file->Child(import);
  const auto site = packageSites_.find(file->SymName(package));
  if (site == packageSites_.end() || !site->second.first) {
    return true;
  }
  const auto [packageFile, scope] = site->second;
  return InScope(packageFile, scope).contains(name) ||
         EnumMayHide(packageFile, scope, name) ||
         !packageFile
              ->sl_collect_all(scope,
                               SL::VObjectType::paPackage_import_declaration)
              .empty() ||
         !packageFile
              ->sl_collect_all(scope,
                               SL::VObjectType::paPackage_export_declaration)
              .empty();
}

auto Declarations::ImportedScope(const SL::FileContent* file, SL::NodeId scope,
                                 SL::NodeId use, std::string_view name)
    -> Site {
  const auto imports =
      file->sl_collect_all(scope, SL::VObjectType::paPackage_import_item);
  const bool hasExplicitImport =
      std::ranges::any_of(imports, [&](const auto import) {
        const auto imported = ImportedName(file, import);
        return LexicalScope(file, import) == scope &&
               Precedes(file, import, use) && imported && *imported == name;
      });
  Site found{};
  for (const auto import : imports) {
    if (LexicalScope(file, import) != scope || !Precedes(file, import, use)) {
      continue;
    }
    const auto imported = ImportedName(file, import);
    // Explicit imports are declarations. Wildcard candidates participate
    // only when there is no explicit import of this name, in either order.
    if (hasExplicitImport ? (!imported || *imported != name)
                          : (imported || !ImportMayBind(file, import, name))) {
      continue;
    }
    const auto package = file->Child(import);
    const auto site = packageSites_.find(file->SymName(package));
    if (site == packageSites_.end() || !site->second.first ||
        (found.first && found != site->second)) {
      return {};
    }
    found = site->second;
  }
  if (!found.first) {
    return {};
  }
  return found;
}

auto Declarations::ImportedValue(const SL::FileContent* file, SL::NodeId scope,
                                 SL::NodeId use, std::string_view name)
    -> const IntegralValue* {
  const auto site = ImportedScope(file, scope, use, name);
  if (!site.first) {
    return nullptr;
  }
  const auto& values = Values(site.first, site.second, {});
  const auto value = values.find(name);
  return value == values.end() ? nullptr : &value->second;
}

auto Declarations::ImportedType(const SL::FileContent* file, SL::NodeId use,
                                std::string_view name) -> Site {
  for (auto scope = LexicalScope(file, use); scope;
       scope = LexicalScope(file, scope)) {
    if (BindingsAt(file, scope, use).contains(name) ||
        EnumMayHide(file, scope, name, use)) {
      return {};
    }
    if (HasImport(file, scope, use, name)) {
      const auto imported = ImportedScope(file, scope, use, name);
      if (!imported.first) {
        return {};
      }
      const auto& bindings = InScope(imported.first, imported.second);
      const auto declaration = bindings.find(name);
      return declaration != bindings.end() && declaration->second &&
                     IsTypeDeclaration(imported.first, declaration->second)
                 ? Site{imported.first, declaration->second}
                 : Site{};
    }
  }
  return {};
}

auto Declarations::HasImport(const SL::FileContent* file, SL::NodeId scope,
                             SL::NodeId use, std::string_view name) -> bool {
  return std::ranges::any_of(
      file->sl_collect_all(scope, SL::VObjectType::paPackage_import_item),
      [&](auto import) {
        return LexicalScope(file, import) == scope &&
               Precedes(file, import, use) && ImportMayBind(file, import, name);
      });
}

auto Declarations::PackageIsVisible(const SL::FileContent* file, SL::NodeId use,
                                    std::string_view name) -> bool {
  using enum SL::VObjectType;
  for (auto scope = LexicalScope(file, use); scope;
       scope = LexicalScope(file, scope)) {
    // The grammar can use class qualification for a package reference.
    // A visible declaration or import can change what the prefix denotes.
    const auto& declarations = BindingsAt(file, scope, use);
    if (const auto entry = declarations.find(name);
        entry != declarations.end() &&
        (!entry->second || IsTypeDeclaration(file, entry->second))) {
      return false;
    }
    for (const auto import :
         file->sl_collect_all(scope, paPackage_import_item)) {
      if (LexicalScope(file, import) == scope && Precedes(file, import, use)) {
        if (ImportMayBind(file, import, name)) {
          return false;
        }
      }
    }
    if (file->Type(scope) == paPackage_declaration) {
      return true;  // Packages cannot see compilation-unit declarations.
    }
    if (file->Type(scope) == paModule_declaration ||
        file->Type(scope) == paSource_text) {
      return std::ranges::none_of(unitDeclarations_,
                                  [&](const Site& site) {
                                    return site.first->SymName(site.second) ==
                                               name &&
                                           (site.first != file ||
                                            Precedes(file, site.second, use));
                                  }) &&
             std::ranges::none_of(unitWildcardImports_, [&](const Site& site) {
               return (site.first != file ||
                       Precedes(file, site.second, use)) &&
                      ImportMayBind(site.first, site.second, name);
             });
    }
  }
  return false;
}

auto Declarations::PackageLookupAt(const SL::FileContent* file, SL::NodeId use)
    -> PackageLookup {
  return [this, file, use](std::string_view name) -> const LocalValues* {
    const auto entry = packageSites_.find(name);
    if (entry == packageSites_.end() || !entry->second.first ||
        !PackageIsVisible(file, use, name)) {
      return nullptr;
    }
    return &Values(entry->second.first, entry->second.second, {});
  };
}

auto Declarations::InScope(const SL::FileContent* file, SL::NodeId scope)
    -> const Bindings& {
  auto [entry, inserted] = bindings_.try_emplace({file, scope});
  if (inserted) {
    const auto bind = [&](SL::NodeId name, SL::NodeId declaration) {
      auto [binding, unique] =
          entry->second.try_emplace(file->SymName(name), declaration);
      if (!unique) {
        binding->second = {};
      }
    };
    for (const auto kind : kScopedDeclarations) {
      for (const auto declaration : file->sl_collect_all(scope, kind)) {
        const auto name = DeclarationName(file, declaration);
        if (name && LexicalScope(file, declaration) == scope) {
          bind(name, declaration);
        }
      }
    }
    const auto bindPort = [&](SL::NodeId name) {
      if (!name || LexicalScope(file, name) != scope) {
        return;
      }
      const auto found = entry->second.find(file->SymName(name));
      if (found != entry->second.end() && found->second &&
          file->Type(file->Parent(name)) !=
              SL::VObjectType::paAnsi_port_declaration &&
          (file->Type(found->second) ==
               SL::VObjectType::paVariable_decl_assignment ||
           file->Type(found->second) ==
               SL::VObjectType::paNet_decl_assignment)) {
        // A non-ANSI port and its completing variable/net declaration
        // describe the same object, not two ambiguous declarations.
        return;
      }
      bind(name, name);
    };
    for (const auto port : file->sl_collect_all(
             scope, SL::VObjectType::paAnsi_port_declaration)) {
      bindPort(AnsiPortName(file, port));
    }
    for (const auto kind :
         {SL::VObjectType::paList_of_port_identifiers,
          SL::VObjectType::paList_of_variable_port_identifiers}) {
      for (const auto list : file->sl_collect_all(scope, kind)) {
        for (auto name = file->Child(list); name; name = file->Sibling(name)) {
          if (IsPortName(file, name)) {
            bindPort(name);
          }
        }
      }
    }
    for (const auto list : file->sl_collect_all(
             scope, SL::VObjectType::paList_of_type_assignments)) {
      if (LexicalScope(file, list) != scope) {
        continue;
      }
      for (auto name = file->Child(list); name; name = file->Sibling(name)) {
        if (file->Type(name) == SL::VObjectType::slStringConst) {
          // Visit only declared names, never references inside default types.
          bind(name, name);
        }
      }
    }
  }
  return entry->second;
}

auto Declarations::ConstantValue(const SL::FileContent* file,
                                 SL::NodeId declaration)
    -> const IntegralValue* {
  using enum SL::VObjectType;
  if (!declaration || file->Type(declaration) != paParam_assignment ||
      IsTypeDeclaration(file, declaration) ||
      !IsLocalParameter(file, declaration)) {
    return nullptr;
  }
  const Site site{file, declaration};
  if (const auto found = constants_.find(site); found != constants_.end()) {
    return &found->second;
  }
  if (!resolvingConstants_.insert(site).second) {
    return nullptr;
  }
  const auto owner = ParameterOwner(file, declaration);
  const auto typeNode = owner ? file->Child(owner) : SL::NodeId{};
  const auto expression = file->Sibling(file->Child(declaration));
  const auto type = ResolveType(file, typeNode);
  std::optional<IntegralValue> value;
  if (expression && (type || !typeNode || !file->Child(typeNode))) {
    // Dependencies are resolved at this declaration's initializer, never
    // against the environment of a later reference to the constant.
    const auto initializer =
        ParseIntegral(file, expression, ConstantsAt(file, expression),
                      PackageLookupAt(file, expression));
    if (initializer) {
      auto width = type ? type->width : 0;
      // An unsized initializer gives an implicit parameter at least 32 bits
      // (6.20.2). Keep its fill semantics until that width is established.
      // Unary/binary results have their own size, unlike a bare fill literal.
      if (width == 0 && initializer->fillsContext) {
        width = kMinimumUnsizedWidth;
      }
      value = EvaluateIntegral(*initializer, width);
    }
  }
  resolvingConstants_.erase(site);
  if (!value) {
    return nullptr;
  }
  if (type) {
    if (type->width != 0) {
      value->bits.resize(type->width,
                         value->isSigned ? value->bits.back() : '0');
    }
    value->isSigned = type->isSigned;
    value->rightBound = type->rightBound;
    value->ascending = type->ascending;
    value->multidimensional = type->dimensions > 1;
  }
  return &constants_.emplace(site, std::move(*value)).first->second;
}

auto Declarations::Values(const SL::FileContent* file, SL::NodeId scope,
                          SL::NodeId use) -> const LocalValues& {
  using enum SL::VObjectType;
  // Each expression has its own visible environment. Only proven constant
  // values are shared, keyed by declaration identity rather than spelling.
  const LookupPoint site{file, scope, use};
  auto& values = values_[site];
  if (!resolving_.insert(site).second) {
    return values;
  }
  const auto& bindings = BindingsAt(file, scope, use);
  const auto parent = LexicalScope(file, scope);
  if (parent) {
    for (const auto& [name, value] : Values(file, parent, use)) {
      if (!bindings.contains(name) && !HasImport(file, scope, use, name) &&
          !EnumMayHide(file, scope, name, use)) {
        values.try_emplace(name, value);
      }
    }
  }
  std::set<std::string_view> importedNames;
  for (const auto import : file->sl_collect_all(scope, paPackage_import_item)) {
    if (LexicalScope(file, import) != scope || !Precedes(file, import, use)) {
      continue;
    }
    if (const auto name = ImportedName(file, import)) {
      importedNames.insert(*name);
    } else {
      const auto package = file->Child(import);
      const auto entry = packageSites_.find(file->SymName(package));
      if (entry != packageSites_.end() && entry->second.first) {
        for (const auto& [name, declaration] :
             InScope(entry->second.first, entry->second.second)) {
          importedNames.insert(name);
        }
      }
    }
  }
  for (const auto name : importedNames) {
    if (!bindings.contains(name)) {
      if (const auto* value = ImportedValue(file, scope, use, name)) {
        values.try_emplace(name, *value);
      }
    }
  }
  for (const auto& [name, declaration] : bindings) {
    if (const auto* value = ConstantValue(file, declaration)) {
      values.try_emplace(name, *value);
    }
  }
  resolving_.erase(site);
  return values;
}

namespace {
// Distinguish an ambiguous type name from a definite value expression.
auto MayNameIndexType(const SL::FileContent* file, SL::NodeId node) -> bool {
  using enum SL::VObjectType;
  while (node) {
    const auto kind = file->Type(node);
    if (kind == slStringConst || kind == paPackage_scope ||
        kind == paClass_scope) {
      return true;
    }
    if (kind != paConstant_expression && kind != paConstant_primary &&
        kind != paPrimary_literal) {
      return false;
    }
    const auto child = file->Child(node);
    const auto next = child ? file->Sibling(child) : SL::NodeId{};
    if (next) {
      if (file->Type(child) == paPackage_scope ||
          file->Type(child) == paClass_scope) {
        return true;
      }
      const auto bit = file->Child(next);
      return file->Type(child) == slStringConst &&
             file->Type(next) == paConstant_select && bit &&
             file->Type(bit) == paConstant_bit_select && !file->Child(bit) &&
             !file->Sibling(bit) && !file->Sibling(next);
    }
    node = child;
  }
  return false;
}

auto DimensionIndex(const SL::FileContent* file, SL::NodeId dimension,
                    size_t& nested, Declarations& declarations)
    -> std::optional<IndexContext> {
  using enum SL::VObjectType;
  if (nested != 0) {
    --nested;
    return {};
  }
  const auto kind = file->Type(dimension) == paVariable_dimension
                        ? file->Child(dimension)
                        : dimension;
  const auto index = kind ? file->Child(kind) : SL::NodeId{};
  if (!kind || !index) {
    return UnknownIndex::UnresolvedDimension;
  }
  if (const auto type = declarations.ResolveType(file, index)) {
    return AssociativeArrayIndex{*type};
  }
  if (file->Type(kind) == paUnpacked_dimension) {
    const auto reference = ReadIndexTypeReference(file, index);
    const auto binding = reference.name.empty() || !reference.package.empty()
                             ? SL::NodeId{}
                             : declarations.Find(file, index, reference.name);
    if (file->Type(index) == paConstant_range ||
        !MayNameIndexType(file, index) ||
        (binding &&
         (file->Type(binding) == paParam_assignment ||
          file->Type(binding) == paEnum_name_declaration) &&
         !IsTypeDeclaration(file, binding)) ||
        declarations.IsConstantReference(file, index, reference)) {
      return FixedArrayIndex{};
    }
  }
  return UnknownIndex::UnresolvedDimension;
}

}  // namespace

auto ArrayIndex(const SL::FileContent* file, const PatternTarget& target,
                Declarations& declarations) -> IndexContext {
  using enum SL::VObjectType;
  auto nested = target.nested;
  auto typeNode = target.explicitType;
  if (!typeNode) {
    const auto declaration = target.declaration;
    if (!declaration) {
      return UnknownIndex::UnboundTarget;
    }
    const auto name =
        IsPortName(file, declaration) ? declaration : file->Child(declaration);
    for (auto dimension = name ? file->Sibling(name) : SL::NodeId{};
         dimension && (file->Type(dimension) == paVariable_dimension ||
                       file->Type(dimension) == paUnpacked_dimension);
         dimension = file->Sibling(dimension)) {
      if (auto index = DimensionIndex(file, dimension, nested, declarations)) {
        return *index;
      }
    }
    if (IsPortName(file, declaration)) {
      typeNode = PortTypeNode(file, declaration);
    } else {
      const auto list = file->Parent(declaration);
      const auto owner = list ? file->Parent(list) : SL::NodeId{};
      typeNode = owner ? file->Child(owner) : SL::NodeId{};
      if (owner && file->Type(owner) == paNet_declaration) {
        // Net kind, strength and delay precede the actual element type.
        for (auto part = file->Child(owner); part; part = file->Sibling(part)) {
          if (file->Type(part) == paData_type_or_implicit) {
            typeNode = part;
            break;
          }
        }
      }
    }
  }
  const auto type = declarations.ResolveArrayType(file, typeNode);
  for (const auto& dimension : type.dimensions) {
    if (auto index = DimensionIndex(dimension.file, dimension.node, nested,
                                    declarations)) {
      return *index;
    }
  }
  if (type.integral && nested < type.integral->dimensions) {
    return FixedArrayIndex{};
  }
  return UnknownIndex::UnsupportedType;
}

}  // namespace ln0813::detail
