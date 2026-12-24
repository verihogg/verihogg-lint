#include "rules/same_file_bind.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include "bind_lookup.h"
#include "main/lint_rules.h"
#include "utils/ast_utils.h"
#include "utils/design_utils.h"
#include "utils/location_utils.h"

void CheckSameFileBind(SL::Design* design, SL::ErrorContainer* errors,
                       SL::SymbolTable* symbols) {
  using enum SL::VObjectType;
  bind_lookup::CheckersByPackage checkersByPackage;
  DesignUtils::ForEachFileContent(design, [&](const SL::FileContent* file) {
    if (file->isLibraryCellFile()) {
      return;
    }
    static const SL::VObjectTypeUnorderedSet kNodes{paBind_directive,
                                                    paModule_declaration};
    const auto nodes = file->sl_collect_all(file->getRootNode(), kNodes);
    const auto nestedModules = IndexNestedModules(file, nodes);
    bind_lookup::InstancesByScope instancesByScope;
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
      const auto target = bind_lookup::ResolveTarget(
          design, file, directive, instancesByScope, nestedModules);
      bool sameFile = source == target.ModuleSourceFile();
      if (!sameFile) {
        const auto nested = bind_lookup::FindNestedBindModule(
            file, instantiation, nestedModules);
        const auto boundDeclaration =
            nested ? bind_lookup::DesignUnitDeclaration{file, *nested}
                   : bind_lookup::InstantiatedDeclaration(design, file,
                                                          instantiation);
        if (source == boundDeclaration.ModuleSourceFile()) {
          const auto name = file->SymName(file->Child(instantiation));
          // A checker declared in the target can shadow the bound module.
          sameFile = nested ? bind_lookup::ResolvesNestedBindModule(
                                  design, boundDeclaration, target, name,
                                  checkersByPackage)
                            : bind_lookup::FindTargetChecker(
                                  design, target, name, checkersByPackage) !=
                                  bind_lookup::CheckerMatch::Declared;
        }
      }
      if (sameFile) {
        ReportError(file, directive, "", verihogg_lint::LINT_SAME_FILE_BIND,
                    errors, symbols);
      }
    }
  });
}
