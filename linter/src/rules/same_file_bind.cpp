#include "rules/same_file_bind.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/Design/ModuleDefinition.h>
#include <Surelog/Library/Library.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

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

// std::nullopt lets the caller try global lookup. A valid path identifies the
// declaration's file. An invalid path stops lookup on an ambiguous name.
auto NestedModuleFile(const SL::FileContent* file, SL::NodeId reference,
                      const NestedModules& modules)
    -> std::optional<SL::PathId> {
  const auto name = file->SymName(reference);
  for (auto scope = FindEnclosingModule(file, reference); scope;
       scope = FindEnclosingModule(file, scope)) {
    std::optional<SL::PathId> match;
    const auto [first, last] = modules.equal_range(scope);
    for (auto entry = first; entry != last; ++entry) {
      const auto declaration = entry->second;
      const auto identifier =
          file->sl_get(file->Child(declaration), slStringConst);
      if (identifier && file->SymName(identifier) == name) {
        if (match) {
          return SL::PathId{};  // Ambiguous in this scope.
        }
        match = file->getFileId(declaration);
      }
    }
    if (match) {
      return match;
    }
  }
  return std::nullopt;
}

auto InstantiatedModuleFile(SL::Design* design, const SL::FileContent* file,
                            SL::NodeId instantiation) -> SL::PathId {
  const auto declaration = file->Definition(instantiation);
  if (!declaration) {
    return {};
  }
  const auto definitionFile = file->GetDefinitionFile(instantiation);
  for (const auto& [id, content] : design->getAllFileContents()) {
    if (id == definitionFile && content != nullptr) {
      if (content->Type(declaration) == paModule_declaration) {
        // The declaration can be in an include within this FileContent.
        return content->getFileId(declaration);
      }
      break;
    }
  }
  return {};
}

auto NamedTargetModuleFile(SL::Design* design, const SL::FileContent* file,
                           SL::NodeId reference,
                           const NestedModules& nestedModules) -> SL::PathId {
  if (const auto nested = NestedModuleFile(file, reference, nestedModules)) {
    return *nested;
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
  return definition->getFileContents().front()->getFileId(
      definition->getNodeIds().front());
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

auto TargetModuleFile(SL::Design* design, const SL::FileContent* file,
                      SL::NodeId directive, InstancesByScope& instancesByScope,
                      const NestedModules& nestedModules) -> SL::PathId {
  const auto target = file->Child(directive);
  if (!target || file->Type(target) != slStringConst) {
    return {};
  }
  const auto name = file->SymName(target);
  if (file->Type(file->Sibling(target)) != paBind_instantiation) {
    // The form with a colon explicitly names a type before the instance list.
    return NamedTargetModuleFile(design, file, target, nestedModules);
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
      if (type && file->Type(type) == slStringConst) {
        if (const auto nested = NestedModuleFile(file, type, nestedModules)) {
          return *nested;
        }
      }
      return InstantiatedModuleFile(design, file, instantiation);
    }
  }
  return NamedTargetModuleFile(design, file, target, nestedModules);
}
}  // namespace

void CheckSameFileBind(SL::Design* design, SL::ErrorContainer* errors,
                       SL::SymbolTable* symbols) {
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
      if (source &&
          (source == InstantiatedModuleFile(design, file, instantiation) ||
           source == TargetModuleFile(design, file, directive, instancesByScope,
                                      nestedModules))) {
        ReportError(file, directive, "", verihogg_lint::LINT_SAME_FILE_BIND,
                    errors, symbols);
      }
    }
  });
}
