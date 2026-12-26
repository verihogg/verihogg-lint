#pragma once

#include <filesystem>
#include <optional>
#include <span>

namespace SURELOG {
class Design;
class ErrorContainer;
class FileContent;
class SymbolTable;
}  // namespace SURELOG

namespace YAML {
class Node;
}

void CheckModuleDeclarationStyle(
    SURELOG::Design* design, SURELOG::ErrorContainer* errors,
    SURELOG::SymbolTable* symbols,
    std::span<const SURELOG::FileContent* const> sources,
    const YAML::Node& options,
    const std::optional<std::filesystem::path>& uvmDir);
