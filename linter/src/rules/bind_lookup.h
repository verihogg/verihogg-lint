#pragma once

#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

#include "utils/ast_utils.h"

namespace bind_lookup {
using InstancesByName = std::unordered_map<std::string_view, SL::NodeId>;
using InstancesByScope =
    std::unordered_map<SL::NodeId, InstancesByName, SL::NodeIdHasher>;

struct PackageCheckers {
  std::unordered_set<std::string_view> names;
  bool incomplete = false;
};

using CheckersByPackage = std::unordered_map<std::string_view, PackageCheckers>;

struct DesignUnitDeclaration {
  const SL::FileContent* file = nullptr;
  SL::NodeId node{};

  auto IsModule() const -> bool {
    return node && file->Type(node) == SL::VObjectType::paModule_declaration;
  }

  auto ModuleSourceFile() const -> SL::PathId {
    return IsModule() ? file->getFileId(node) : SL::PathId{};
  }
};

enum class CheckerMatch : std::uint8_t { None, Possible, Declared };

auto InstantiatedDeclaration(SL::Design* design, const SL::FileContent* file,
                             SL::NodeId instantiation) -> DesignUnitDeclaration;

auto ResolveTarget(SL::Design* design, const SL::FileContent* file,
                   SL::NodeId directive, InstancesByScope& instancesByScope,
                   const NestedModules& nestedModules) -> DesignUnitDeclaration;

auto FindTargetChecker(SL::Design* design, DesignUnitDeclaration target,
                       std::string_view name,
                       CheckersByPackage& checkersByPackage) -> CheckerMatch;

auto FindNestedBindModule(const SL::FileContent* file, SL::NodeId instantiation,
                          const NestedModules& nestedModules)
    -> std::optional<SL::NodeId>;

auto IsNestedModuleVisible(DesignUnitDeclaration nested,
                           DesignUnitDeclaration target) -> bool;

auto ResolvesNestedBindModule(SL::Design* design, DesignUnitDeclaration nested,
                              DesignUnitDeclaration target,
                              std::string_view name,
                              CheckersByPackage& checkersByPackage) -> bool;
}  // namespace bind_lookup
