#include "rules/module_declaration_style.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Common/NodeId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/SourceCompile/VObjectTypes.h>
#include <yaml-cpp/yaml.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"
#include "utils/uvm_path.h"

namespace SL = SURELOG;

namespace {
enum class Style : std::uint8_t { Ansi, NonAnsi };

constexpr std::string_view kAnsi = "ANSI";
constexpr std::string_view kNonAnsi = "non-ANSI";

auto ReadStyle(const YAML::Node& options) -> std::optional<Style> {
  if (!options.IsDefined() || options.IsNull()) {
    return {};
  }
  if (!options.IsMap()) {
    std::cerr << "MODULE_DECLARATION_STYLE: expected a mapping for rule "
                 "options. Using the majority style.\n";
    return {};
  }
  const auto style = options["styleName"];
  if (!style.IsDefined() || style.IsNull()) {
    return {};
  }
  if (style.IsScalar()) {
    const auto& name = style.Scalar();
    if (name.empty()) {
      return {};
    }
    if (name == kAnsi) {
      return Style::Ansi;
    }
    if (name == kNonAnsi) {
      return Style::NonAnsi;
    }
  }
  std::cerr << "MODULE_DECLARATION_STYLE: styleName must be ANSI or non-ANSI. "
               "Using the majority style.\n";
  return {};
}

auto ReadModuleStyle(const SL::FileContent* file, SL::NodeId header)
    -> std::optional<Style> {
  using enum SL::VObjectType;
  if (file->Type(header) == paModule_ansi_header) {
    const auto ports = file->sl_get(header, paList_of_port_declarations);
    if (ports && file->sl_get(ports, paAnsi_port_declaration)) {
      return Style::Ansi;
    }
  } else if (file->Type(header) == paModule_nonansi_header) {
    const auto ports = file->sl_get(header, paList_of_ports);
    if (ports) {
      // Surelog represents empty parentheses as a port node with no child.
      for (const auto port : file->sl_get_all(ports, paPort)) {
        if (file->Child(port)) {
          return Style::NonAnsi;
        }
      }
    }
  }
  return {};
}

struct ModuleLocation {
  const SL::FileContent* file;
  SL::NodeId name;
};
}  // namespace

void CheckModuleDeclarationStyle(
    SL::Design* /*design*/, SL::ErrorContainer* errors,
    SL::SymbolTable* symbols, std::span<const SL::FileContent* const> sources,
    const YAML::Node& options,
    const std::optional<std::filesystem::path>& uvmDir) {
  using enum SL::VObjectType;
  auto expected = ReadStyle(options);
  std::vector<ModuleLocation> ansi;
  std::vector<ModuleLocation> nonAnsi;
  for (const auto* file : sources) {
    for (const auto declaration :
         file->sl_collect_all(file->getRootNode(), paModule_declaration)) {
      const auto header = file->Child(declaration);
      // Extern prototypes also have a header, but no endmodule token.
      if (!header || !file->sl_get(declaration, paENDMODULE)) {
        continue;
      }
      const auto style = ReadModuleStyle(file, header);
      const auto name = file->sl_get(header, slStringConst);
      if (!style || !name) {
        continue;
      }
      if (uvmDir) {
        const auto source = file->getFileId(name);
        // The dispatcher already filters the top-level source file.
        if (source != file->getFileId() &&
            uvm::IsUvmFile(SL::FileSystem::getInstance()->toPath(source),
                           *uvmDir)) {
          continue;
        }
      }
      auto& modules = *style == Style::Ansi ? ansi : nonAnsi;
      modules.push_back({file, name});
    }
  }
  if (!expected) {
    if (ansi.size() == nonAnsi.size()) {
      return;
    }
    expected = ansi.size() > nonAnsi.size() ? Style::Ansi : Style::NonAnsi;
  }

  const bool expectAnsi = *expected == Style::Ansi;
  const auto& violations = expectAnsi ? nonAnsi : ansi;
  const auto expectedName = expectAnsi ? kAnsi : kNonAnsi;
  for (const auto& [file, name] : violations) {
    ReportError(file, name, expectedName,
                verihogg_lint::LINT_MODULE_DECLARATION_STYLE, errors, symbols);
  }
}
