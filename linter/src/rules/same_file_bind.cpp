#include "rules/same_file_bind.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/Design/ModuleDefinition.h>
#include <Surelog/Library/Library.h>
#include <Surelog/Package/Package.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

#include "main/lint_rules.h"
#include "utils/ast_utils.h"
#include "utils/design_utils.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using enum SL::VObjectType;

using InstancesByName = std::unordered_map<std::string_view, SL::NodeId>;
using InstancesByScope =
    std::unordered_map<SL::NodeId, InstancesByName, SL::NodeIdHasher>;
using NestedModules =
    std::unordered_multimap<SL::NodeId, SL::NodeId, SL::NodeIdHasher>;

auto NestedScopeStops() -> const SL::VObjectTypeUnorderedSet& {
  static const SL::VObjectTypeUnorderedSet kScopes{
      paModule_declaration,      paInterface_declaration,
      paProgram_declaration,     paClass_declaration,
      paFunction_declaration,    paTask_declaration,
      paChecker_declaration,     paIf_generate_construct,
      paCase_generate_construct, paLoop_generate_construct,
      paGenerate_begin_end_block};
  return kScopes;
}

struct PackageCheckers {
  std::unordered_set<std::string_view> names;
  bool incomplete = false;
};

using CheckersByPackage = std::unordered_map<std::string_view, PackageCheckers>;

struct DesignUnitDeclaration {
  const SL::FileContent* file = nullptr;
  SL::NodeId node{};

  auto IsModule() const -> bool {
    return node && file->Type(node) == paModule_declaration;
  }

  auto ModuleSourceFile() const -> SL::PathId {
    return IsModule() ? file->getFileId(node) : SL::PathId{};
  }
};

// std::nullopt lets the caller try global lookup. A valid node identifies the
// declaration. An invalid node stops lookup on an ambiguous name.
auto FindNestedModule(const SL::FileContent* file, SL::NodeId reference,
                      const NestedModules& modules)
    -> std::optional<SL::NodeId> {
  if (modules.empty() || !reference || file->Type(reference) != slStringConst) {
    return std::nullopt;
  }
  const auto name = file->SymName(reference);
  for (auto scope = FindEnclosingModule(file, reference); scope;
       scope = FindEnclosingModule(file, scope)) {
    SL::NodeId match{};
    const auto [first, last] = modules.equal_range(scope);
    for (auto entry = first; entry != last; ++entry) {
      const auto declaration = entry->second;
      const auto identifier =
          file->sl_get(file->Child(declaration), slStringConst);
      if (identifier && file->SymName(identifier) == name) {
        if (match) {
          return SL::NodeId{};  // Ambiguous in this scope.
        }
        match = declaration;
      }
    }
    if (match) {
      return match;
    }
  }
  return std::nullopt;
}

auto InstantiatedDeclaration(SL::Design* design, const SL::FileContent* file,
                             SL::NodeId instantiation)
    -> DesignUnitDeclaration {
  const auto declaration = file->Definition(instantiation);
  if (!declaration) {
    return {};
  }
  const auto definitionFile = file->GetDefinitionFile(instantiation);
  for (const auto& [id, content] : design->getAllFileContents()) {
    if (id == definitionFile && content != nullptr) {
      const auto type = content->Type(declaration);
      if (type == paModule_declaration || type == paInterface_declaration) {
        return {content, declaration};
      }
      break;
    }
  }
  return {};
}

auto NamedTarget(SL::Design* design, const SL::FileContent* file,
                 SL::NodeId reference, const NestedModules& nestedModules)
    -> DesignUnitDeclaration {
  if (const auto nested = FindNestedModule(file, reference, nestedModules)) {
    return {file, *nested};
  }
  const auto target = file->SymName(reference);
  const auto* library = file->getLibrary();
  const auto* definition =
      library == nullptr
          ? nullptr
          : design->getModuleDefinition(std::string{library->getName()} + "@" +
                                        std::string{target});
  if (definition == nullptr) {
    for (const auto& [name, candidate] : design->getModuleDefinitions()) {
      const auto separator = name.find('@');
      if (name.substr(separator == std::string_view::npos
                          ? 0
                          : separator + 1) != target) {
        continue;
      }
      if (definition != nullptr) {
        return {};  // The target name matches multiple libraries.
      }
      definition = candidate;
    }
  }
  if (definition == nullptr ||
      (definition->getType() != paModule_declaration &&
       definition->getType() != paInterface_declaration)) {
    return {};
  }
  return {definition->getFileContents().front(),
          definition->getNodeIds().front()};
}

auto IndexScopeInstances(const SL::FileContent* file, SL::NodeId scope,
                         const SL::VObjectTypeUnorderedSet& stops)
    -> InstancesByName {
  static const SL::VObjectTypeUnorderedSet kInstantiations{
      paModule_instantiation, paInterface_instantiation, paUdp_instantiation};
  static const SL::VObjectTypeUnorderedSet kInstances{paHierarchical_instance,
                                                      paUdp_instance};
  InstancesByName instances;
  for (const auto instantiation :
       file->sl_collect_all(scope, kInstantiations, stops)) {
    for (const auto instance : file->sl_get_all(instantiation, kInstances)) {
      const auto name = file->sl_get(instance, paName_of_instance);
      if (!name) {
        continue;
      }
      const auto [entry, inserted] = instances.try_emplace(
          file->SymName(file->Child(name)), instantiation);
      if (!inserted) {
        // Keep ambiguous names present so lookup stops in this scope.
        entry->second = {};
      }
    }
  }
  return instances;
}

auto ResolveTarget(SL::Design* design, const SL::FileContent* file,
                   SL::NodeId directive, InstancesByScope& instancesByScope,
                   const NestedModules& nestedModules)
    -> DesignUnitDeclaration {
  const auto target = file->Child(directive);
  if (!target || file->Type(target) != slStringConst) {
    return {};
  }
  const auto name = file->SymName(target);
  if (file->Type(file->Sibling(target)) != paBind_instantiation) {
    // The form with a colon explicitly names a type before the instance list.
    return NamedTarget(design, file, target, nestedModules);
  }

  // An unqualified instance in scope takes precedence over a module type.
  static const SL::VObjectTypeUnorderedSet kScopes{paModule_declaration,
                                                   paInterface_declaration,
                                                   paGenerate_begin_end_block};
  static const auto kStops = [] {
    auto stops = kScopes;
    stops.insert({paBind_directive, paIf_generate_construct,
                  paCase_generate_construct, paLoop_generate_construct});
    return stops;
  }();
  SL::VObjectType scopeType = slNoType;
  // sl_parent also considers its starting node, so advance past each scope.
  for (auto scope = file->sl_parent(directive, kScopes, scopeType); scope;
       scope = file->sl_parent(file->Parent(scope), kScopes, scopeType)) {
    const auto [entry, inserted] = instancesByScope.try_emplace(scope);
    auto& instances = entry->second;
    if (inserted) {
      instances = IndexScopeInstances(file, scope, kStops);
    }
    if (const auto match = instances.find(name); match != instances.end()) {
      const auto instantiation = match->second;
      if (!instantiation) {
        return {};
      }
      // Without elaboration, Surelog can miss a nested module or link to a
      // top-level module with the same name.
      const auto type = file->Child(instantiation);
      if (const auto nested = FindNestedModule(file, type, nestedModules)) {
        return {file, *nested};
      }
      return InstantiatedDeclaration(design, file, instantiation);
    }
  }
  return NamedTarget(design, file, target, nestedModules);
}

auto CollectPackageCheckers(SL::Design* design, std::string_view name)
    -> PackageCheckers {
  static const SL::VObjectTypeUnorderedSet kDeclarations{
      paChecker_declaration, paPackage_export_declaration};
  const auto [first, last] = design->getPackageDefinitions().equal_range(name);
  PackageCheckers result{.names = {}, .incomplete = first == last};
  for (auto entry = first; entry != last; ++entry) {
    const auto& files = entry->second->getFileContents();
    const auto& roots = entry->second->getNodeIds();
    for (std::size_t i = 0; i < roots.size(); ++i) {
      const auto* file = files.at(i);
      for (const auto node : file->sl_collect_all(roots.at(i), kDeclarations,
                                                  NestedScopeStops())) {
        if (file->Type(node) == paPackage_export_declaration) {
          // A re-export can make a checker from another package visible.
          result.incomplete = true;
        } else {
          result.names.insert(file->SymName(file->Child(node)));
        }
      }
    }
  }
  return result;
}

enum class CheckerMatch : std::uint8_t { None, Possible, Declared };

auto FindImportedChecker(SL::Design* design, const SL::FileContent* file,
                         SL::NodeId import, std::string_view name,
                         CheckersByPackage& checkersByPackage) -> CheckerMatch {
  const auto package = file->Child(import);
  if (!package || file->Type(package) != slStringConst) {
    return CheckerMatch::Possible;
  }
  const auto member = file->Sibling(package);
  bool explicitName = false;
  if (member && file->Type(member) == slStringConst) {
    const auto imported = file->SymName(member);
    explicitName = imported == name;
    if (imported != "*" && !explicitName) {
      return CheckerMatch::None;
    }
  }
  const auto packageName = file->SymName(package);
  const auto [entry, inserted] = checkersByPackage.try_emplace(packageName);
  if (inserted) {
    entry->second = CollectPackageCheckers(design, packageName);
  }
  if (entry->second.names.contains(name)) {
    // A wildcard candidate can be hidden by a local declaration.
    return explicitName ? CheckerMatch::Declared : CheckerMatch::Possible;
  }
  return entry->second.incomplete ? CheckerMatch::Possible : CheckerMatch::None;
}

auto FindTargetChecker(SL::Design* design, DesignUnitDeclaration target,
                       std::string_view name,
                       CheckersByPackage& checkersByPackage) -> CheckerMatch {
  static const SL::VObjectTypeUnorderedSet kDeclarations{paChecker_declaration,
                                                         paPackage_import_item};
  auto result = CheckerMatch::None;
  const auto* file = target.file;
  for (auto scope = target.node; scope;
       scope = FindEnclosingModule(file, scope)) {
    for (const auto declaration :
         file->sl_collect_all(scope, kDeclarations, NestedScopeStops())) {
      auto match = CheckerMatch::None;
      if (file->Type(declaration) == paChecker_declaration) {
        if (file->SymName(file->Child(declaration)) == name) {
          match = CheckerMatch::Declared;
        }
      } else {
        match = FindImportedChecker(design, file, declaration, name,
                                    checkersByPackage);
      }
      if (match == CheckerMatch::Declared) {
        // A declaration in an enclosing scope may be hidden in the target.
        return scope == target.node ? match : CheckerMatch::Possible;
      }
      if (match == CheckerMatch::Possible) {
        result = match;
      }
    }
  }
  return result;
}

auto IsNestedModuleVisible(DesignUnitDeclaration nested,
                           DesignUnitDeclaration target) -> bool {
  if (target.file != nested.file || !target.IsModule()) {
    return false;
  }
  const auto* file = nested.file;
  const auto owner = FindEnclosingModule(file, nested.node);
  for (auto scope = target.node; scope;
       scope = FindEnclosingModule(file, scope)) {
    if (scope == owner) {
      return true;
    }
  }
  return false;
}
}  // namespace

void CheckSameFileBind(SL::Design* design, SL::ErrorContainer* errors,
                       SL::SymbolTable* symbols) {
  CheckersByPackage checkersByPackage;
  DesignUtils::ForEachFileContent(design, [&](const SL::FileContent* file) {
    if (file->isLibraryCellFile()) {
      return;
    }
    static const SL::VObjectTypeUnorderedSet kNodes{paBind_directive,
                                                    paModule_declaration};
    const auto nodes = file->sl_collect_all(file->getRootNode(), kNodes);
    NestedModules nestedModules;
    for (const auto node : nodes) {
      if (file->Type(node) == paModule_declaration) {
        // Extern prototypes also have a header, but no endmodule token.
        if (const auto owner = FindEnclosingModule(file, node);
            owner && file->sl_get(node, paENDMODULE)) {
          nestedModules.emplace(owner, node);
        }
      }
    }
    InstancesByScope instancesByScope;
    for (const auto directive : nodes) {
      if (file->Type(directive) != paBind_directive) {
        continue;
      }
      const auto bound = file->sl_get(directive, paBind_instantiation);
      const auto instantiation = bound ? file->Child(bound) : SL::NodeId{};
      if (!instantiation) {
        continue;
      }
      const auto source = file->getFileId(directive);
      if (!source) {
        continue;
      }
      const auto target = ResolveTarget(design, file, directive,
                                        instancesByScope, nestedModules);
      bool sameFile = source == target.ModuleSourceFile();
      if (!sameFile) {
        const auto boundType = file->Child(instantiation);
        const auto nested =
            file->Type(instantiation) == paModule_instantiation
                ? FindNestedModule(file, boundType, nestedModules)
                : std::nullopt;
        const auto boundDeclaration =
            nested ? DesignUnitDeclaration{file, *nested}
                   : InstantiatedDeclaration(design, file, instantiation);
        if (source == boundDeclaration.ModuleSourceFile() &&
            (!nested || IsNestedModuleVisible(boundDeclaration, target))) {
          // A checker declared in the target can shadow the compiled module.
          const auto checker = FindTargetChecker(
              design, target, file->SymName(boundType), checkersByPackage);
          sameFile = nested ? checker == CheckerMatch::None
                            : checker != CheckerMatch::Declared;
        }
      }
      if (sameFile) {
        ReportError(file, directive, "", verihogg_lint::LINT_SAME_FILE_BIND,
                    errors, symbols);
      }
    }
  });
}
