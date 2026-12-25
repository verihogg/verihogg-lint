#include "rules/named_port_connections.h"

#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/SourceCompile/VObjectTypes.h>
#include <yaml-cpp/node/convert.h>      // NOLINT(misc-include-cleaner)
#include <yaml-cpp/node/detail/impl.h>  // NOLINT(misc-include-cleaner)
#include <yaml-cpp/node/node.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "bind_lookup.h"
#include "main/lint_rules.h"
#include "utils/ast_utils.h"
#include "utils/location_utils.h"
#include "utils/string_utils.h"

namespace SL = SURELOG;

namespace {
constexpr std::string_view kModule = "module";
constexpr std::string_view kInterface = "interface";
constexpr std::string_view kProgram = "program";

struct ElementKinds {
  bool modules = true;
  bool interfaces = true;
  bool programs = true;
};

struct Options {
  std::size_t minimumPorts = 3;
  ElementKinds kinds;
};

auto ReadElementKinds(std::string_view remaining)
    -> std::optional<ElementKinds> {
  ElementKinds result{.modules = false, .interfaces = false, .programs = false};
  for (;;) {
    const auto comma = remaining.find(',');
    const auto kind = Trim(std::string{remaining.substr(0, comma)});
    if (kind == kModule) {
      result.modules = true;
    } else if (kind == kInterface) {
      result.interfaces = true;
    } else if (kind == kProgram) {
      result.programs = true;
    } else {
      return {};
    }
    if (comma == std::string_view::npos) {
      return result;
    }
    remaining.remove_prefix(comma + 1);
  }
}

auto ReadOptions(const YAML::Node& node) -> Options {
  Options result;
  if (!node.IsDefined() || node.IsNull()) {
    return result;
  }
  if (!node.IsMap()) {
    std::cerr << "NAMED_PORT_CONNECTIONS: expected a mapping for rule options. "
                 "Using defaults.\n";
    return result;
  }
  if (const auto threshold = node["checkIffNofPortsGreaterThan"]) {
    constexpr int kInvalidThreshold = -1;
    const auto minimum = threshold.as<int>(kInvalidThreshold);
    if (minimum < 0) {
      std::cerr
          << "NAMED_PORT_CONNECTIONS: checkIffNofPortsGreaterThan must be "
             "a non-negative integer. Using "
          << result.minimumPorts << ".\n";
    } else {
      result.minimumPorts = static_cast<std::size_t>(minimum);
    }
  }
  if (const auto kinds = node["elementKind"]) {
    if (const auto parsed = ReadElementKinds(kinds.as<std::string>(""))) {
      result.kinds = *parsed;
    } else {
      std::cerr << "NAMED_PORT_CONNECTIONS: invalid elementKind. "
                   "Checking modules, interfaces and programs.\n";
    }
  }
  return result;
}

struct Ports {
  std::size_t count = 0;
  std::vector<std::size_t> unnamedPositions;
};

struct CheckerNames {
  std::unordered_set<std::string_view> declared{};
  std::unordered_set<std::string_view> imported{};
  bool mayImportMore = false;

  auto MayContain(std::string_view name) const -> bool {
    return declared.contains(name) || imported.contains(name) || mayImportMore;
  }
};

struct CheckerScopes {
  std::unordered_set<std::string_view> declaredNames{};
  CheckerNames compilationUnit{};
  std::unordered_map<
      const SL::FileContent*,
      std::unordered_map<SL::NodeId, CheckerNames, SL::NodeIdHasher>>
      byFile{};
};

auto EnclosingCheckerScope(const SL::FileContent* file, SL::NodeId node)
    -> SL::NodeId {
  using enum SL::VObjectType;
  static const SL::VObjectTypeUnorderedSet kScopes{paModule_declaration,
                                                   paInterface_declaration,
                                                   paProgram_declaration,
                                                   paPackage_declaration,
                                                   paChecker_declaration,
                                                   paClass_declaration,
                                                   paFunction_declaration,
                                                   paTask_declaration,
                                                   paGenerate_begin_end_block,
                                                   paSeq_block,
                                                   paPar_block};
  for (auto scope = file->Parent(node); scope; scope = file->Parent(scope)) {
    const auto kind = file->Type(scope);
    if (kScopes.contains(kind)) {
      return scope;
    }
    if (kind == paGenerate_item) {
      const auto parent = file->Type(file->Parent(scope));
      if (parent == paIf_generate_construct || parent == paCase_generate_item ||
          parent == paLoop_generate_construct) {
        return scope;  // A single-item generate branch also introduces a scope.
      }
    }
  }
  return {};
}

auto CollectCheckerScopes(SL::Design* design) -> CheckerScopes {
  using enum SL::VObjectType;
  static const SL::VObjectTypeUnorderedSet kDeclarations{
      paChecker_declaration, paPackage_import_item,
      paPackage_export_declaration};
  CheckerScopes result;
  std::unordered_map<std::string_view, CheckerNames> packages;
  std::vector<std::pair<const SL::FileContent*, SL::NodeId>> imports;
  for (const auto& [id, file] : design->getAllFileContents()) {
    if (file == nullptr) {
      continue;
    }
    for (const auto node :
         file->sl_collect_all(file->getRootNode(), kDeclarations)) {
      const auto kind = file->Type(node);
      if (kind == paPackage_import_item) {
        imports.emplace_back(file, node);
        continue;
      }
      const auto scope = EnclosingCheckerScope(file, node);
      const auto inPackage =
          scope && file->Type(scope) == paPackage_declaration;
      auto& checkers =
          inPackage
              ? packages[file->SymName(file->sl_get(scope, slStringConst))]
          : scope ? result.byFile[file][scope]
                  : result.compilationUnit;
      if (kind == paChecker_declaration) {
        const auto name = file->SymName(file->Child(node));
        checkers.declared.insert(name);
        result.declaredNames.insert(name);
      } else {
        checkers.mayImportMore = true;  // The package may re-export a checker.
      }
    }
  }
  for (const auto& [file, node] : imports) {
    const auto name = file->Child(node);
    const auto package = packages.find(file->SymName(name));
    if (package == packages.end()) {
      continue;
    }
    const auto member = file->Sibling(name);
    const auto imported = member ? file->SymName(member) : "*";
    const auto& candidates = package->second;
    const auto scope = EnclosingCheckerScope(file, node);
    auto& visible = scope ? result.byFile[file][scope] : result.compilationUnit;
    if (imported == "*") {
      visible.imported.insert(candidates.declared.begin(),
                              candidates.declared.end());
      visible.mayImportMore |= candidates.mayImportMore;
    } else if (candidates.MayContain(imported)) {
      visible.imported.insert(imported);
    }
  }
  return result;
}

auto HasLocalChecker(const SL::FileContent* file, SL::NodeId reference,
                     const CheckerScopes& checkers) -> bool {
  const auto scopes = checkers.byFile.find(file);
  if (scopes == checkers.byFile.end()) {
    return false;
  }
  const auto scope =
      scopes->second.find(EnclosingCheckerScope(file, reference));
  return scope != scopes->second.end() &&
         scope->second.declared.contains(file->SymName(reference));
}

auto MaySeeChecker(const SL::FileContent* file, SL::NodeId reference,
                   const CheckerScopes& checkers) -> bool {
  const auto name = file->SymName(reference);
  if (!checkers.declaredNames.contains(name)) {
    return false;
  }
  // With a shared compilation unit, file-level declarations can be visible
  // across input files. Keep the compiled lookup for these names.
  if (checkers.compilationUnit.MayContain(name)) {
    return true;
  }
  const auto scopes = checkers.byFile.find(file);
  if (scopes == checkers.byFile.end()) {
    return false;
  }
  for (auto scope = EnclosingCheckerScope(file, reference); scope;
       scope = EnclosingCheckerScope(file, scope)) {
    const auto candidates = scopes->second.find(scope);
    if (candidates != scopes->second.end() &&
        candidates->second.MayContain(name)) {
      return true;
    }
  }
  return false;
}

auto HasExternalPortName(const SL::FileContent* file, SL::NodeId port) -> bool {
  using enum SL::VObjectType;
  const auto expression = file->Child(port);
  if (!expression) {
    return false;
  }
  if (file->Type(expression) == slStringConst) {
    return true;  // Explicit .port(expression) name.
  }
  const auto reference = file->sl_get(expression, paPort_reference);
  const auto identifier = reference ? file->Child(reference) : SL::NodeId{};
  // A bare identifier spans the whole expression. Surelog uses the same
  // wrapper nodes for a select or a one-element concatenation.
  return identifier && file->Type(identifier) == slStringConst &&
         file->Line(expression) == file->Line(identifier) &&
         file->Column(expression) == file->Column(identifier) &&
         file->EndLine(expression) == file->EndLine(identifier) &&
         file->EndColumn(expression) == file->EndColumn(identifier);
}

auto ReadPorts(const SL::FileContent* file, SL::NodeId declaration,
               const ElementKinds& kinds) -> std::optional<Ports> {
  using enum SL::VObjectType;
  const auto kind = file->Type(declaration);
  const bool enabled = (kind == paModule_declaration && kinds.modules) ||
                       (kind == paInterface_declaration && kinds.interfaces) ||
                       (kind == paProgram_declaration && kinds.programs);
  if (!enabled) {
    return {};
  }
  static const SL::VObjectTypeUnorderedSet kHeaders{
      paModule_ansi_header,    paModule_nonansi_header,
      paInterface_ansi_header, paInterface_nonansi_header,
      paProgram_ansi_header,   paProgram_nonansi_header};
  const auto headers = file->sl_get_all(declaration, kHeaders);
  if (headers.empty()) {
    return {};
  }
  const auto header = headers.front();
  if (const auto ports = file->sl_get(header, paList_of_port_declarations)) {
    return Ports{
        .count = file->sl_get_all(ports, paAnsi_port_declaration).size(),
        .unnamedPositions = {}};
  }
  if (const auto ports = file->sl_get(header, paList_of_ports)) {
    Ports result;
    std::size_t position = 0;
    for (const auto port : file->sl_get_all(ports, paPort)) {
      // Retain empty slots in the order without counting them as ports.
      if (file->Child(port)) {
        ++result.count;
      }
      if (!HasExternalPortName(file, port)) {
        result.unnamedPositions.push_back(position);
      }
      ++position;
    }
    return result;
  }
  return {};
}

auto HasReplaceablePositionalConnections(
    const SL::FileContent* file, SL::NodeId instance,
    const std::vector<std::size_t>& unnamedPositions) -> bool {
  using enum SL::VObjectType;
  if (file->Type(instance) == paUdp_instance) {
    // Surelog can parse a positional interface/program instance as a UDP.
    // Its ordered terminals are direct children rather than a port list.
    // This syntax has no empty terminals, so a connected unnamed port must
    // fall within the number of terminals supplied.
    static const SL::VObjectTypeUnorderedSet kTerminals{paNet_lvalue,
                                                        paExpression};
    const auto count = file->sl_get_all(instance, kTerminals).size();
    return count != 0 &&
           (unnamedPositions.empty() || unnamedPositions.front() >= count);
  }
  const auto ports = file->sl_get(instance, paList_of_port_connections);
  if (!ports) {
    return false;
  }
  bool hasPositionalConnection = false;
  std::size_t position = 0;
  for (const auto connection :
       file->sl_get_all(ports, paOrdered_port_connection)) {
    if (file->sl_get(connection, paExpression)) {
      if (std::ranges::binary_search(unnamedPositions, position)) {
        return false;
      }
      hasPositionalConnection = true;
    }
    ++position;
  }
  return hasPositionalConnection;
}
}  // namespace

void CheckNamedPortConnections(SL::Design* design, SL::ErrorContainer* errors,
                               SL::SymbolTable* symbols,
                               std::span<const SL::FileContent* const> sources,
                               const YAML::Node& options,
                               const std::optional<std::filesystem::path>&
                               /*uvmDir*/) {
  using enum SL::VObjectType;
  const auto settings = ReadOptions(options);
  static const SL::VObjectTypeUnorderedSet kDeclarationsAndInstances{
      paModule_declaration,    paChecker_declaration,
      paModule_instantiation,  paInterface_instantiation,
      paProgram_instantiation, paUdp_instantiation};
  static const SL::VObjectTypeUnorderedSet kInstances{paHierarchical_instance,
                                                      paUdp_instance};
  std::map<SL::PathId, const SL::FileContent*, SL::PathIdLessThanComparer>
      files;
  for (const auto& [id, file] : design->getAllFileContents()) {
    if (file != nullptr) {
      files.try_emplace(id, file);
    }
  }
  bind_lookup::CheckersByPackage bindCheckers;
  std::optional<CheckerScopes> checkerScopes;
  const auto getCheckerScopes = [&]() -> const CheckerScopes& {
    if (!checkerScopes) {
      checkerScopes = CollectCheckerScopes(design);
    }
    return *checkerScopes;
  };
  for (const auto* file : sources) {
    const auto nodes =
        file->sl_collect_all(file->getRootNode(), kDeclarationsAndInstances);
    const auto nestedModules = IndexNestedModules(file, nodes);
    bind_lookup::InstancesByScope bindInstances;
    const bool hasCheckers = std::ranges::any_of(nodes, [file](auto node) {
      return file->Type(node) == paChecker_declaration;
    });
    for (const auto node : nodes) {
      const auto kind = file->Type(node);
      if (kind == paModule_declaration || kind == paChecker_declaration) {
        continue;
      }
      // Surelog can link a nested module reference to a same-named global one.
      const auto reference = file->Child(node);
      const auto parent = file->Parent(node);
      const bool inBind = file->Type(parent) == paBind_instantiation;
      const auto compiled = file->Definition(node);
      auto nested = inBind ? std::nullopt
                           : FindNestedModule(file, reference, nestedModules);
      if (inBind && !compiled) {
        nested = bind_lookup::FindNestedBindModule(file, node, nestedModules);
        if (nested && *nested) {
          const auto directive = file->Parent(parent);
          const auto target = bind_lookup::ResolveTarget(
              design, file, directive, bindInstances, nestedModules);
          if (!bind_lookup::IsNestedModuleVisible({file, *nested}, target) ||
              bind_lookup::FindTargetChecker(
                  design, target, file->SymName(reference), bindCheckers) !=
                  bind_lookup::CheckerMatch::None) {
            nested = std::nullopt;
          }
        }
      } else if (nested && *nested &&
                 MaySeeChecker(file, reference, getCheckerScopes())) {
        nested = std::nullopt;
      }
      const auto declaration = nested ? *nested : compiled;
      if (!declaration) {
        continue;
      }
      const auto* declarationFile = file;
      if (!nested) {
        const auto location = files.find(file->GetDefinitionFile(node));
        if (location == files.end()) {
          continue;
        }
        declarationFile = location->second;
      }
      const auto ports =
          ReadPorts(declarationFile, declaration, settings.kinds);
      if (!ports || ports->count < settings.minimumPorts) {
        continue;
      }
      // Surelog may link a directly declared checker to a same-named module.
      if (inBind && compiled && reference &&
          file->Type(reference) == slStringConst) {
        const auto target = bind_lookup::ResolveTarget(
            design, file, file->Parent(parent), bindInstances, nestedModules);
        if (bind_lookup::FindTargetChecker(
                design, target, file->SymName(reference), bindCheckers) ==
            bind_lookup::CheckerMatch::Declared) {
          continue;
        }
      }
      if (!inBind && hasCheckers && reference &&
          file->Type(reference) == slStringConst &&
          HasLocalChecker(file, reference, getCheckerScopes())) {
        continue;
      }
      for (const auto instance : file->sl_get_all(node, kInstances)) {
        const auto name =
            file->Child(file->sl_get(instance, paName_of_instance));
        if (name && HasReplaceablePositionalConnections(
                        file, instance, ports->unnamedPositions)) {
          ReportError(file, name, file->SymName(name),
                      verihogg_lint::LINT_NAMED_PORT_CONNECTIONS, errors,
                      symbols);
        }
      }
    }
  }
}
