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
#include <iostream>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "main/lint_rules.h"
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

auto HasEnoughPorts(const SL::FileContent* file, SL::NodeId declaration,
                    const Options& options) -> bool {
  using enum SL::VObjectType;
  switch (file->Type(declaration)) {
    case paModule_declaration:
      if (!options.kinds.modules) {
        return false;
      }
      break;
    case paInterface_declaration:
      if (!options.kinds.interfaces) {
        return false;
      }
      break;
    case paProgram_declaration:
      if (!options.kinds.programs) {
        return false;
      }
      break;
    default:
      return false;
  }
  static const SL::VObjectTypeUnorderedSet kHeaders{
      paModule_ansi_header,    paModule_nonansi_header,
      paInterface_ansi_header, paInterface_nonansi_header,
      paProgram_ansi_header,   paProgram_nonansi_header};
  const auto headers = file->sl_get_all(declaration, kHeaders);
  if (headers.empty()) {
    return false;
  }
  const auto header = headers.front();
  if (const auto ports = file->sl_get(header, paList_of_port_declarations)) {
    return file->sl_get_all(ports, paAnsi_port_declaration).size() >=
           options.minimumPorts;
  }
  if (const auto ports = file->sl_get(header, paList_of_ports)) {
    // An empty () can carry one childless Port node.
    const auto declarations = file->sl_get_all(ports, paPort);
    return std::ranges::count_if(declarations, [file](SL::NodeId port) {
             return static_cast<bool>(file->Child(port));
           }) >= static_cast<std::ptrdiff_t>(options.minimumPorts);
  }
  return false;
}

auto HasPositionalConnection(const SL::FileContent* file, SL::NodeId instance)
    -> bool {
  using enum SL::VObjectType;
  if (file->Type(instance) == paUdp_instance) {
    // Surelog can parse a positional interface/program instance as a UDP.
    // Its ordered terminals are direct children rather than a port list.
    return file->sl_get(instance, paNet_lvalue) ||
           file->sl_get(instance, paExpression);
  }
  const auto ports = file->sl_get(instance, paList_of_port_connections);
  return ports && std::ranges::any_of(
                      file->sl_get_all(ports, paOrdered_port_connection),
                      [file](SL::NodeId connection) {
                        return static_cast<bool>(file->Child(connection));
                      });
}
}  // namespace

void CheckNamedPortConnections(SL::Design* design, SL::ErrorContainer* errors,
                               SL::SymbolTable* symbols,
                               std::span<const SL::FileContent* const> sources,
                               const YAML::Node& options) {
  using enum SL::VObjectType;
  const auto settings = ReadOptions(options);
  static const SL::VObjectTypeUnorderedSet kInstantiations{
      paModule_instantiation, paInterface_instantiation,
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
  for (const auto* file : sources) {
    for (const auto node :
         file->sl_collect_all(file->getRootNode(), kInstantiations)) {
      const auto declaration = file->Definition(node);
      const auto location = files.find(file->GetDefinitionFile(node));
      if (!declaration || location == files.end() ||
          !HasEnoughPorts(location->second, declaration, settings)) {
        continue;
      }
      for (const auto instance : file->sl_get_all(node, kInstances)) {
        const auto name =
            file->Child(file->sl_get(instance, paName_of_instance));
        if (name && HasPositionalConnection(file, instance)) {
          ReportError(file, name, file->SymName(name),
                      verihogg_lint::LINT_NAMED_PORT_CONNECTIONS, errors,
                      symbols);
        }
      }
    }
  }
}
