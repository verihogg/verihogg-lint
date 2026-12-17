#pragma once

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
  // A dimension expression can look like a name even if it cannot be read.
  bool mayNameDimension = false;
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

  // Cache nodes in the scope. Visibility still depends on the use site.
  struct ScopeDeclarations {
    Bindings bindings;
    std::vector<SL::NodeId> imports;
    std::vector<SL::NodeId> enumNames;
  };

  auto Precedes(const SL::FileContent* file, SL::NodeId declaration,
                SL::NodeId use) -> bool;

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

  auto PackageForImport(const SL::FileContent* file, SL::NodeId import) const
      -> Site;

  auto WildcardMayBind(const Site& package, std::string_view name) -> bool;

  // nullopt means no import can bind the name. An empty Site inside an
  // engaged optional means the import blocks outer lookup but is unresolved.
  auto ImportedScope(const SL::FileContent* file, SL::NodeId scope,
                     std::string_view name, SL::NodeId use)
      -> std::optional<Site>;

  auto FindTypeDeclaration(const SL::FileContent* file, SL::NodeId use,
                           std::string_view name) -> Site;

  auto PackageIsVisible(const SL::FileContent* file, SL::NodeId use,
                        std::string_view name) -> bool;

  auto ConstantLookupAt(const SL::FileContent* file, SL::NodeId use)
      -> ConstantLookup;

  auto InScope(const SL::FileContent* file, SL::NodeId scope)
      -> const ScopeDeclarations&;

  auto ConstantValue(const SL::FileContent* file, SL::NodeId declaration)
      -> const IntegralValue*;

  auto FindConstant(const SL::FileContent* file, SL::NodeId scope,
                    SL::NodeId use, std::string_view name)
      -> const IntegralValue*;

  std::map<const SL::FileContent*, std::map<SL::NodeId, size_t>> order_;
  std::map<Site, ScopeDeclarations> scopes_;
  std::map<Site, IntegralValue> constants_;
  std::set<Site> resolvingConstants_;
  std::map<std::string_view, Site> packageSites_;
  std::set<std::tuple<const SL::FileContent*, SL::NodeId, SL::NodeId,
                      std::string_view>>
      resolvingLookups_;
  std::vector<Site> unitDeclarations_;
  std::vector<Site> unitWildcardImports_;
};

struct UnknownIndex {};
struct FixedArrayIndex {};
struct AssociativeArrayIndex {
  size_t width;
};
using IndexContext =
    std::variant<UnknownIndex, FixedArrayIndex, AssociativeArrayIndex>;

auto AnsiPortName(const SL::FileContent* file, SL::NodeId port) -> SL::NodeId;
auto IsPortName(const SL::FileContent* file, SL::NodeId name) -> bool;

auto ArrayIndex(const SL::FileContent* file, const PatternTarget& target,
                Declarations& declarations) -> IndexContext;

}  // namespace ln0813::detail
