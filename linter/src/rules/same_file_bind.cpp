#include "rules/same_file_bind.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/Design/ModuleDefinition.h>
#include <Surelog/Library/Library.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <string>
#include <string_view>

#include "main/lint_rules.h"
#include "utils/design_utils.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using enum SL::VObjectType;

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
                           std::string_view target) -> SL::PathId {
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

auto TargetModuleFile(SL::Design* design, const SL::FileContent* file,
                      SL::NodeId directive) -> SL::PathId {
  const auto target = file->Child(directive);
  if (!target || file->Type(target) != slStringConst) {
    return {};
  }
  const auto name = file->SymName(target);
  if (file->Type(file->Sibling(target)) != paBind_instantiation) {
    // The form with a colon explicitly names a type before the instance list.
    return NamedTargetModuleFile(design, file, name);
  }

  // An unqualified instance in scope takes precedence over a module type.
  static const SL::VObjectTypeUnorderedSet kScopes{paModule_declaration,
                                                   paInterface_declaration,
                                                   paGenerate_begin_end_block};
  static const SL::VObjectTypeUnorderedSet kInstantiations{
      paModule_instantiation, paInterface_instantiation, paUdp_instantiation};
  static const SL::VObjectTypeUnorderedSet kInstances{paHierarchical_instance,
                                                      paUdp_instance};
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
    SL::NodeId matchingInstantiation;
    for (const auto instantiation :
         file->sl_collect_all(scope, kInstantiations, kStops)) {
      for (const auto instance : file->sl_get_all(instantiation, kInstances)) {
        const auto instanceName = file->sl_get(instance, paName_of_instance);
        if (instanceName && file->SymName(file->Child(instanceName)) == name) {
          if (matchingInstantiation) {
            return {};
          }
          matchingInstantiation = instantiation;
        }
      }
    }
    if (matchingInstantiation) {
      return InstantiatedModuleFile(design, file, matchingInstantiation);
    }
  }
  return NamedTargetModuleFile(design, file, name);
}
}  // namespace

void CheckSameFileBind(SL::Design* design, SL::ErrorContainer* errors,
                       SL::SymbolTable* symbols) {
  DesignUtils::ForEachFileContent(design, [&](const SL::FileContent* file) {
    if (file->isLibraryCellFile()) {
      return;
    }
    for (const auto directive :
         file->sl_collect_all(file->getRootNode(), paBind_directive)) {
      const auto bound = file->sl_get(directive, paBind_instantiation);
      const auto instantiation = bound ? file->Child(bound) : SL::NodeId{};
      if (!instantiation) {
        continue;
      }
      const auto source = file->getFileId(directive);
      if (source &&
          (source == InstantiatedModuleFile(design, file, instantiation) ||
           source == TargetModuleFile(design, file, directive))) {
        ReportError(file, directive, "", verihogg_lint::LINT_SAME_FILE_BIND,
                    errors, symbols);
      }
    }
  });
}
