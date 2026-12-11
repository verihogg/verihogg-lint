#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "duplicate_assignment_pattern_key_numeric.h"

namespace ln0813::detail {

struct PatternTarget {
  SL::NodeId declaration;
  size_t nested = 0;
  SL::NodeId explicitType = {};
};

struct IntegralTypeInfo {
  size_t width;
  bool isSigned;
  int rightBound;
  bool ascending = false;
  size_t dimensions = 0;
};

struct TypeDimension {
  const SL::FileContent* file;
  SL::NodeId node;
};

struct ResolvedArrayType {
  std::vector<TypeDimension> dimensions;
  std::optional<IntegralTypeInfo> integral;
};

struct IndexTypeReference {
  std::string_view package;
  std::string_view name;
};

class Declarations {
 public:
  explicit Declarations(std::span<const SL::FileContent* const> files);

  auto Find(const SL::FileContent* file, SL::NodeId use, std::string_view name)
      -> SL::NodeId;

  auto ResolveType(const SL::FileContent* file, SL::NodeId node)
      -> std::optional<IntegralTypeInfo>;

  auto ResolveArrayType(const SL::FileContent* file, SL::NodeId node)
      -> ResolvedArrayType;

  auto IsConstantReference(const SL::FileContent* file, SL::NodeId use,
                           const IndexTypeReference& reference) -> bool;

  auto Evaluate(const SL::FileContent* file, SL::NodeId node, size_t width)
      -> std::optional<IntegralValue>;

 private:
  using Site = std::pair<const SL::FileContent*, SL::NodeId>;
  using Bindings = std::map<std::string_view, SL::NodeId>;

  auto Precedes(const SL::FileContent* file, SL::NodeId declaration,
                SL::NodeId use) const -> bool;

  // nullopt: no declaration is visible at this reference point.
  // A valid NodeId: the visible declaration.
  // An invalid NodeId inside an engaged optional: an ambiguous binding that
  // still hides outer declarations. Test the optional before the NodeId.
  auto BindingAt(const SL::FileContent* file, SL::NodeId scope,
                 std::string_view name, SL::NodeId use)
      -> std::optional<SL::NodeId>;

  // Surelog drops generated enum ranges from both AST and UHDM. A base
  // identifier may also introduce numbered names, so do not inherit them.
  auto EnumMayHide(const SL::FileContent* file, SL::NodeId scope,
                   std::string_view name, SL::NodeId use = {}) -> bool;

  auto ImportMayBind(const SL::FileContent* file, SL::NodeId import,
                     std::string_view name) -> bool;

  auto ImportedScope(const SL::FileContent* file, SL::NodeId scope,
                     SL::NodeId use, std::string_view name) -> Site;

  auto ImportedValue(const SL::FileContent* file, SL::NodeId scope,
                     SL::NodeId use, std::string_view name)
      -> const IntegralValue*;

  auto ImportedType(const SL::FileContent* file, SL::NodeId use,
                    std::string_view name) -> Site;

  auto HasImport(const SL::FileContent* file, SL::NodeId scope, SL::NodeId use,
                 std::string_view name) -> bool;

  auto PackageIsVisible(const SL::FileContent* file, SL::NodeId use,
                        std::string_view name) -> bool;

  auto ConstantLookupAt(const SL::FileContent* file, SL::NodeId use)
      -> ConstantLookup;

  auto InScope(const SL::FileContent* file, SL::NodeId scope)
      -> const Bindings&;

  auto ConstantValue(const SL::FileContent* file, SL::NodeId declaration)
      -> const IntegralValue*;

  auto FindConstant(const SL::FileContent* file, SL::NodeId scope,
                    SL::NodeId use, std::string_view name)
      -> const IntegralValue*;

  std::span<const SL::FileContent* const> files_;
  std::map<Site, size_t> order_;
  std::map<Site, Bindings> bindings_;
  std::map<Site, IntegralValue> constants_;
  std::set<Site> resolvingConstants_;
  std::map<std::string_view, Site> packageSites_;
  std::set<std::tuple<const SL::FileContent*, SL::NodeId, SL::NodeId,
                      std::string_view>>
      resolvingLookups_;
  std::vector<Site> unitDeclarations_;
  std::vector<Site> unitWildcardImports_;
};

struct FixedArrayIndex {};
struct AssociativeArrayIndex {
  IntegralTypeInfo type;
};
enum class UnknownIndex : std::uint8_t {
  UnboundTarget,
  UnresolvedDimension,
  UnsupportedType,
};
using IndexContext =
    std::variant<UnknownIndex, FixedArrayIndex, AssociativeArrayIndex>;

auto AnsiPortName(const SL::FileContent* file, SL::NodeId port) -> SL::NodeId;
auto IsPortName(const SL::FileContent* file, SL::NodeId name) -> bool;

auto ArrayIndex(const SL::FileContent* file, const PatternTarget& target,
                Declarations& declarations) -> IndexContext;

}  // namespace ln0813::detail
