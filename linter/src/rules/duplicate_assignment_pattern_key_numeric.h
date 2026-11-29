#pragma once

#include <Surelog/Common/NodeId.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace SURELOG {
class FileContent;
}

namespace ln0813::detail {
namespace SL = SURELOG;

using KeySignature = std::vector<std::pair<SL::VObjectType, std::string>>;

// Keep width and signedness until the value is ready to become an index.
struct IntegralValue {
  std::string bits;  // Least significant bit first.
  bool isSigned;
  int rightBound = 0;
  bool ascending = false;
  bool multidimensional = false;
};

constexpr size_t kMaximumWidth = 65536;
constexpr size_t kMinimumUnsizedWidth = 32;

// Returned values belong to the declaration cache, not the lookup callback.
using ConstantLookup = std::function<const IntegralValue*(
    std::string_view package, std::string_view name)>;

struct IntegralExpression {
  IntegralValue value;
  SL::VObjectType operation = SL::VObjectType::slNoType;
  std::vector<IntegralExpression> operands;
  size_t width;
  bool fillsContext = false;
};

auto ParseIntegral(const SL::FileContent* file, SL::NodeId node,
                   const ConstantLookup& lookup)
    -> std::optional<IntegralExpression>;

auto EvaluateIntegral(const IntegralExpression& expression, size_t contextWidth)
    -> std::optional<IntegralValue>;

auto EvaluateIntegral(const SL::FileContent* file, SL::NodeId node,
                      const ConstantLookup& lookup, size_t contextWidth = 0)
    -> std::optional<IntegralValue>;

auto SmallInteger(const IntegralValue& value) -> std::optional<int>;

auto NumericSignature(IntegralValue value, std::optional<size_t> indexWidth)
    -> KeySignature;

}  // namespace ln0813::detail
