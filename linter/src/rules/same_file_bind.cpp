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

struct ModuleDeclaration {
  const SL::FileContent* file = nullptr;
  SL::NodeId node{};

  auto SourceFile() const -> SL::PathId {
    return node ? file->getFileId(node) : SL::PathId{};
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

auto InstantiatedModule(SL::Design* design, const SL::FileContent* file,
                        SL::NodeId instantiation) -> ModuleDeclaration {
  const auto declaration = file->Definition(instantiation);
  if (!declaration) {
    return {};
  }
  const auto definitionFile = file->GetDefinitionFile(instantiation);
  for (const auto& [id, content] : design->getAllFileContents()) {
    if (id == definitionFile && content != nullptr) {
      if (content->Type(declaration) == paModule_declaration) {
        return {content, declaration};
      }
      break;
    }
  }
  return {};
}

auto NamedTargetModule(SL::Design* design, const SL::FileContent* file,
                       SL::NodeId reference, const NestedModules& nestedModules)
    -> ModuleDeclaration {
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
  if (definition == nullptr || definition->getType() != paModule_declaration) {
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

auto TargetModule(SL::Design* design, const SL::FileContent* file,
                  SL::NodeId directive, InstancesByScope& instancesByScope,
                  const NestedModules& nestedModules) -> ModuleDeclaration {
  const auto target = file->Child(directive);
  if (!target || file->Type(target) != slStringConst) {
    return {};
  }
  const auto name = file->SymName(target);
  if (file->Type(file->Sibling(target)) != paBind_instantiation) {
    // The form with a colon explicitly names a type before the instance list.
    return NamedTargetModule(design, file, target, nestedModules);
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
      return InstantiatedModule(design, file, instantiation);
    }
  }
  return NamedTargetModule(design, file, target, nestedModules);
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

auto ImportMayProvideChecker(SL::Design* design, const SL::FileContent* file,
                             SL::NodeId import, std::string_view name,
                             CheckersByPackage& checkersByPackage) -> bool {
  const auto package = file->Child(import);
  if (!package || file->Type(package) != slStringConst) {
    return true;
  }
  const auto member = file->Sibling(package);
  if (member && file->Type(member) == slStringConst) {
    const auto imported = file->SymName(member);
    if (imported != "*" && imported != name) {
      return false;
    }
  }
  const auto packageName = file->SymName(package);
  const auto [entry, inserted] = checkersByPackage.try_emplace(packageName);
  if (inserted) {
    entry->second = CollectPackageCheckers(design, packageName);
  }
  return entry->second.incomplete || entry->second.names.contains(name);
}

auto CanBindNestedModule(SL::Design* design, const SL::FileContent* file,
                         SL::NodeId nested, std::string_view name,
                         ModuleDeclaration target,
                         CheckersByPackage& checkersByPackage) -> bool {
  if (target.file != file) {
    return false;
  }
  static const SL::VObjectTypeUnorderedSet kDeclarations{paChecker_declaration,
                                                         paPackage_import_item};
  const auto owner = FindEnclosingModule(file, nested);
  bool visible = false;
  for (auto scope = target.node; scope;
       scope = FindEnclosingModule(file, scope)) {
    // Surelog can parse a checker instance as a module instantiation.
    for (const auto declaration :
         file->sl_collect_all(scope, kDeclarations, NestedScopeStops())) {
      if (file->Type(declaration) == paChecker_declaration) {
        if (file->SymName(file->Child(declaration)) == name) {
          return false;
        }
      } else if (ImportMayProvideChecker(design, file, declaration, name,
                                         checkersByPackage)) {
        return false;
      }
    }
    visible = visible || scope == owner;
  }
  return visible;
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
        if (const auto owner = FindEnclosingModule(file, node)) {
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
      const auto boundType = file->Child(instantiation);
      const auto nested = file->Type(instantiation) == paModule_instantiation
                              ? FindNestedModule(file, boundType, nestedModules)
                              : std::nullopt;
      bool sameFile =
          !nested &&
          source ==
              InstantiatedModule(design, file, instantiation).SourceFile();
      if (!sameFile) {
        const auto target = TargetModule(design, file, directive,
                                         instancesByScope, nestedModules);
        // A nested bound module must be visible where bind inserts its
        // instance.
        sameFile = source == target.SourceFile() ||
                   (nested && *nested && source == file->getFileId(*nested) &&
                    CanBindNestedModule(design, file, *nested,
                                        file->SymName(boundType), target,
                                        checkersByPackage));
      }
      if (sameFile) {
        ReportError(file, directive, "", verihogg_lint::LINT_SAME_FILE_BIND,
                    errors, symbols);
      }
    }
  });
}
