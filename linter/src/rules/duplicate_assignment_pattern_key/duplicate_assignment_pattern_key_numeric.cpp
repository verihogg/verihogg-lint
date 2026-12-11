#include "duplicate_assignment_pattern_key_numeric.h"

#include <Surelog/Design/FileContent.h>
#include <uhdm/NumUtils.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <memory>
#include <ranges>
#include <system_error>
#include <utility>

namespace ln0813::detail {
namespace {
void Negate(std::string& bits) {
  bool carry = true;
  for (auto& bit : bits) {
    const bool inverted = bit == '0';
    bit = inverted != carry ? '1' : '0';
    carry = inverted && carry;
  }
}

auto ParseHexLiteral(std::string_view digits, size_t width, bool isSigned)
    -> std::optional<IntegralValue> {
  // Validate even digits that will be truncated. hexToBin also accepts non-hex
  // characters, which do not have a supported numeric value here.
  if (digits.find_first_not_of("0123456789abcdefABCDEF") !=
      std::string_view::npos) {
    return {};
  }
  constexpr size_t kBitsPerHexDigit = 4;
  const auto maximumWidth = width == 0 ? kMaximumWidth : width;
  const auto maximumDigits =
      (maximumWidth + kBitsPerHexDigit - 1) / kBitsPerHexDigit;
  if (digits.size() > maximumDigits) {
    const auto discardedDigits = digits.size() - maximumDigits;
    const auto prefix = digits.substr(0, discardedDigits);
    if (width == 0 && prefix.find_first_not_of('0') != std::string_view::npos) {
      return {};
    }
    digits.remove_prefix(discardedDigits);
  }
  auto bits = UHDM::NumUtils::hexToBin(digits);
  bits.erase(0, bits.find_first_not_of('0'));
  std::ranges::reverse(bits);
  bits.resize(width == 0 ? std::max(kMinimumUnsizedWidth, bits.size()) : width,
              '0');
  return IntegralValue{std::move(bits), isSigned};
}

/// Preserve literal width and signedness, including decimals beyond 64 bits.
/// @sa SURELOG::ExprBuilder::fromString, which can return zero width and lose
/// signedness for unsized signed decimal literals.
auto ParseLiteral(std::string spelling) -> std::optional<IntegralValue> {
  std::erase(spelling, '_');
  const auto apostrophe = spelling.find('\'');
  const auto text = std::string_view(spelling);
  auto digits = text;
  size_t width = 0;
  constexpr unsigned kDecimalRadix = 10;
  constexpr unsigned kHexadecimalRadix = 16;
  unsigned radix = kDecimalRadix;
  bool isSigned = apostrophe == std::string_view::npos;
  if (!isSigned) {
    if (apostrophe != 0) {
      const auto size = text.substr(0, apostrophe);
      const auto end = std::to_address(size.end());
      const auto result =
          std::from_chars(std::to_address(size.begin()), end, width);
      if (result.ec != std::errc{} || result.ptr != end || width == 0 ||
          width > kMaximumWidth) {
        return {};
      }
    }
    digits = text.substr(apostrophe + 1);
    if (digits.starts_with('s') || digits.starts_with('S')) {
      isSigned = true;
      digits.remove_prefix(1);
    }
    if (digits.size() < 2) {
      return {};
    }
    constexpr std::string_view kRadixLetters = "bBoOdDhH";
    constexpr std::array kRadices{2U, 8U, kDecimalRadix, kHexadecimalRadix};
    const auto base = kRadixLetters.find(digits.front());
    if (base == std::string_view::npos) {
      return {};
    }
    radix = kRadices.at(base / 2);
    digits.remove_prefix(1);
  }
  if (digits.empty()) {
    return {};
  }
  if (radix == kHexadecimalRadix) {
    return ParseHexLiteral(digits, width, isSigned);
  }

  std::string bits;
  for (const auto digit : digits) {
    if (digit < '0' || digit >= '0' + static_cast<int>(radix)) {
      return {};
    }
    auto value = static_cast<unsigned>(digit - '0');
    for (auto& bit : bits) {
      value += bit == '1' ? radix : 0U;
      bit = (value % 2) != 0 ? '1' : '0';
      value /= 2;
    }
    while (value != 0 && (width == 0 || bits.size() < width)) {
      if (bits.size() == kMaximumWidth) {
        return {};
      }
      bits.push_back((value % 2) != 0 ? '1' : '0');
      value /= 2;
    }
  }
  if (width == 0) {
    // Unsized decimal values are signed, with room for a positive sign bit.
    width =
        std::max(kMinimumUnsizedWidth,
                 bits.size() + (isSigned && radix == kDecimalRadix ? 1 : 0));
  }
  if (width > kMaximumWidth) {
    return {};
  }
  bits.resize(width, '0');
  return IntegralValue{std::move(bits), isSigned};
}

auto IsShift(SL::VObjectType operation) -> bool {
  using enum SL::VObjectType;
  return operation == paBinOp_ShiftLeft || operation == paBinOp_ShiftRight ||
         operation == paBinOp_ArithShiftLeft ||
         operation == paBinOp_ArithShiftRight;
}

auto IsBitwise(SL::VObjectType operation) -> bool {
  using enum SL::VObjectType;
  return operation == paBinOp_BitwAnd || operation == paBinOp_BitwOr ||
         operation == paBinOp_BitwXor;
}

auto ParseConstantReference(const SL::FileContent* file, SL::NodeId first,
                            const ConstantLookup& lookup)
    -> std::optional<IntegralExpression> {
  using enum SL::VObjectType;
  std::string_view packageName;
  auto name = first;
  if (file->Type(first) == paPackage_scope) {
    const auto package = file->Child(first);
    if (!package || file->Type(package) != slStringConst ||
        file->Sibling(package)) {
      return {};
    }
    packageName = file->SymName(package);
    name = file->Sibling(first);
  }
  if (!name || file->Type(name) != slStringConst) {
    return {};
  }
  const auto* found = lookup(packageName, file->SymName(name));
  if (!found) {
    return {};
  }
  const auto& value = *found;
  const auto select = file->Sibling(name);
  if (!select) {
    return IntegralExpression{value, slNoType, {}, value.bits.size()};
  }
  const auto bit = file->Child(select);
  if (file->Type(select) != paConstant_select || file->Sibling(select) ||
      !bit || file->Type(bit) != paConstant_bit_select || file->Sibling(bit)) {
    return {};
  }
  const auto expression = file->Child(bit);
  if (!expression) {
    return IntegralExpression{value, slNoType, {}, value.bits.size()};
  }
  if (file->Sibling(expression) || value.multidimensional) {
    return {};
  }
  const auto subscript = EvaluateIntegral(file, expression, lookup, 0);
  const auto index = subscript ? SmallInteger(*subscript) : std::nullopt;
  if (!index) {
    return {};
  }
  const int offset =
      value.ascending ? value.rightBound - *index : *index - value.rightBound;
  if (offset < 0 || static_cast<size_t>(offset) >= value.bits.size()) {
    return {};
  }
  return IntegralExpression{
      {std::string(1, value.bits.at(static_cast<size_t>(offset))), false},
      slNoType,
      {},
      1};
}

}  // namespace

auto ParseIntegral(const SL::FileContent* file, SL::NodeId node,
                   const ConstantLookup& lookup)
    -> std::optional<IntegralExpression> {
  if (!node) {
    return {};
  }
  using enum SL::VObjectType;
  const auto type = file->Type(node);
  if (type == paNumber_Tick0 || type == paNumber_Tick1) {
    return IntegralExpression{
        {type == paNumber_Tick1 ? "1" : "0", false}, slNoType, {}, 1, true};
  }
  if (type == paNumber_1Tickb0 || type == paNumber_1Tickb1 ||
      type == paNumber_1TickB0 || type == paNumber_1TickB1) {
    const bool one = type == paNumber_1Tickb1 || type == paNumber_1TickB1;
    return IntegralExpression{{one ? "1" : "0", false}, slNoType, {}, 1};
  }
  if (type == slIntConst) {
    auto value = ParseLiteral(std::string(file->SymName(node)));
    if (!value) {
      return {};
    }
    const auto width = value->bits.size();
    return IntegralExpression{std::move(*value), slNoType, {}, width};
  }
  if (type == slStringConst) {
    return ParseConstantReference(file, node, lookup);
  }
  switch (type) {
    case paConstant_expression:
    case paConstant_primary:
    case paPrimary_literal:
    case paConstant_param_expression:
    case paConstant_mintypmax_expression:
      break;
    default:
      return {};
  }
  const auto first = file->Child(node);
  if (!first) {
    return {};
  }
  const auto second = file->Sibling(first);
  if (!second) {
    return ParseIntegral(file, first, lookup);
  }
  if (type == paConstant_primary &&
      (file->Type(first) == paPackage_scope ||
       (file->Type(first) == slStringConst &&
        file->Type(second) == paConstant_select))) {
    return ParseConstantReference(file, first, lookup);
  }
  const auto third = file->Sibling(second);
  if (!third && (file->Type(first) == paUnary_Minus ||
                 file->Type(first) == paUnary_Plus)) {
    auto operand = ParseIntegral(file, second, lookup);
    if (!operand) {
      return {};
    }
    IntegralExpression expression{
        {{}, operand->value.isSigned}, file->Type(first), {}, operand->width};
    expression.operands.push_back(std::move(*operand));
    return expression;
  }
  if (!third || file->Sibling(third)) {
    return {};
  }
  const auto operation = file->Type(second);
  if (operation != paBinOp_Plus && operation != paBinOp_Minus &&
      operation != paBinOp_Mult && operation != paBinOp_MultMult &&
      operation != paBinOp_Div && operation != paBinOp_Percent &&
      !IsShift(operation) && !IsBitwise(operation)) {
    return {};
  }
  auto left = ParseIntegral(file, first, lookup);
  auto right = ParseIntegral(file, third, lookup);
  if (!left || !right) {
    return {};
  }
  const bool selfDeterminedRight =
      IsShift(operation) || operation == paBinOp_MultMult;
  IntegralExpression expression{
      {{},
       left->value.isSigned && (selfDeterminedRight || right->value.isSigned)},
      operation,
      {},
      selfDeterminedRight ? left->width : std::max(left->width, right->width)};
  expression.operands.reserve(2);
  expression.operands.push_back(std::move(*left));
  expression.operands.push_back(std::move(*right));
  return expression;
}

namespace {
void AddBits(std::string& bits, std::string_view right, size_t offset = 0) {
  unsigned carry = 0;
  for (size_t index = offset; index < bits.size(); ++index) {
    carry += (bits.at(index) == '1' ? 1U : 0U) +
             (right.at(index - offset) == '1' ? 1U : 0U);
    bits.at(index) = carry % 2 != 0 ? '1' : '0';
    carry /= 2;
  }
}

constexpr size_t kMaximumQuadraticWidth = 4096;

// Multiplication is commutative.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
auto MultiplyBits(std::string_view left, std::string_view right)
    -> std::string {
  const auto width = left.size();
  if (width > kMaximumQuadraticWidth) {
    return {};
  }
  std::string product(width, '0');
  for (size_t offset = 0; offset < width; ++offset) {
    if (right.at(offset) == '1') {
      AddBits(product, left, offset);
    }
  }
  return product;
}

/// Keep integer powers exact modulo the result width.
/// @sa UHDM::ExprEval::reduceExpr, which folds integer powers via std::pow.
auto PowerBits(std::string base, const IntegralValue& exponent, bool isSigned)
    -> std::string {
  const auto width = base.size();
  std::string result(width, '0');
  const auto highestBit = exponent.bits.find_last_of('1');
  if (highestBit == std::string::npos) {
    result.front() = '1';
    return result;
  }
  if (exponent.isSigned && exponent.bits.back() == '1') {
    if (base.find('1') == std::string::npos) {
      return {};  // Zero raised to a negative exponent is unknown.
    }
    if (isSigned && base.find('0') == std::string::npos) {
      if (exponent.bits.front() == '1') {
        return base;
      }
      result.front() = '1';
    } else if (base.front() == '1' && base.find_last_of('1') == 0) {
      result.front() = '1';
    }
    return result;
  }
  // Bound total work, not just result width, before repeated squaring.
  constexpr size_t kPowerWorkBudget = size_t{32} * 1024 * 1024;
  if (width > kMaximumQuadraticWidth ||
      highestBit + 1 > kPowerWorkBudget / width / width / 2) {
    return {};
  }
  result.front() = '1';
  for (size_t bit = 0; bit <= highestBit; ++bit) {
    if (exponent.bits.at(bit) == '1') {
      result = MultiplyBits(result, base);
    }
    if (bit != highestBit) {
      base = MultiplyBits(base, base);
    }
  }
  return result;
}

auto DivideBits(std::string dividend, std::string divisor, bool isSigned,
                SL::VObjectType operation) -> std::string {
  const bool returnRemainder = operation == SL::VObjectType::paBinOp_Percent;
  if (dividend.size() > kMaximumQuadraticWidth ||
      divisor.find('1') == std::string::npos) {
    return {};
  }
  const bool negativeDividend = isSigned && dividend.back() == '1';
  const bool negativeDivisor = isSigned && divisor.back() == '1';
  if (negativeDividend) {
    Negate(dividend);
  }
  if (negativeDivisor) {
    Negate(divisor);
  }
  const auto width = dividend.size();
  // Use one extra bit so shifting a remainder cannot overflow.
  divisor.push_back('0');
  auto subtraction = divisor;
  Negate(subtraction);
  std::string remainder(width + 1, '0');
  for (size_t index = width; index > 0; --index) {
    std::shift_right(remainder.begin(), remainder.end(), 1);
    remainder.front() = dividend.at(index - 1);
    const bool subtract = !std::lexicographical_compare(
        remainder.rbegin(), remainder.rend(), divisor.rbegin(), divisor.rend());
    dividend.at(index - 1) = subtract ? '1' : '0';
    if (subtract) {
      AddBits(remainder, subtraction);
    }
  }
  remainder.pop_back();
  auto result = returnRemainder ? std::move(remainder) : std::move(dividend);
  if (returnRemainder ? negativeDividend
                      : negativeDividend != negativeDivisor) {
    Negate(result);
  }
  return result;
}

auto ShiftBits(std::string bits, std::string_view amount,
               SL::VObjectType operation, bool isSigned) -> std::string {
  using enum SL::VObjectType;
  size_t distance = 0;
  for (const auto bit : amount | std::views::reverse) {
    distance = distance * 2 + (bit == '1' ? 1U : 0U);
    if (distance >= bits.size()) {
      distance = bits.size();
      break;
    }
  }
  const auto count = static_cast<std::string::difference_type>(distance);
  if (operation == paBinOp_ShiftLeft || operation == paBinOp_ArithShiftLeft) {
    const auto retained = std::shift_right(bits.begin(), bits.end(), count);
    std::fill(bits.begin(), retained, '0');
  } else {
    const char fill =
        operation == paBinOp_ArithShiftRight && isSigned ? bits.back() : '0';
    const auto retained = std::shift_left(bits.begin(), bits.end(), count);
    std::fill(retained, bits.end(), fill);
  }
  return bits;
}

/// Propagate evaluation width to operands that inherit it.
/// @sa SURELOG::ExprBuilder::evalExpr, which does not take the index width.
/// @sa UHDM::ExprEval::reduceExpr, whose integer paths use 64-bit arithmetic
/// and fold signed arithmetic right shifts as unsigned shifts.
auto EvaluateBits(const IntegralExpression& expression, size_t width,
                  bool isSigned) -> std::string {
  using enum SL::VObjectType;
  if (expression.operands.empty()) {
    auto bits = expression.value.bits;
    bits.resize(width, expression.fillsContext || isSigned ? bits.back() : '0');
    return bits;
  }
  auto bits = EvaluateBits(expression.operands.front(), width, isSigned);
  if (expression.operands.size() == 1) {
    if (expression.operation == paUnary_Minus && !bits.empty()) {
      Negate(bits);
    }
    return bits;
  }
  if (bits.empty()) {
    return {};
  }
  const auto& rightOperand = expression.operands.back();
  if (IsShift(expression.operation)) {
    const auto amount = EvaluateBits(rightOperand, rightOperand.width,
                                     rightOperand.value.isSigned);
    return amount.empty() ? std::string{}
                          : ShiftBits(std::move(bits), amount,
                                      expression.operation, isSigned);
  }
  if (expression.operation == paBinOp_MultMult) {
    const bool exponentSigned = rightOperand.value.isSigned;
    auto exponent =
        EvaluateBits(rightOperand, rightOperand.width, exponentSigned);
    if (exponent.empty()) {
      return {};
    }
    return PowerBits(std::move(bits),
                     IntegralValue{std::move(exponent), exponentSigned},
                     isSigned);
  }
  auto right = EvaluateBits(rightOperand, width, isSigned);
  if (right.empty()) {
    return {};
  }
  if (expression.operation == paBinOp_Div ||
      expression.operation == paBinOp_Percent) {
    return DivideBits(std::move(bits), std::move(right), isSigned,
                      expression.operation);
  }
  if (IsBitwise(expression.operation)) {
    for (size_t index = 0; index < width; ++index) {
      const bool leftBit = bits.at(index) == '1';
      const bool rightBit = right.at(index) == '1';
      bool bit = leftBit != rightBit;
      if (expression.operation == paBinOp_BitwAnd) {
        bit = leftBit && rightBit;
      } else if (expression.operation == paBinOp_BitwOr) {
        bit = leftBit || rightBit;
      }
      bits.at(index) = bit ? '1' : '0';
    }
    return bits;
  }
  if (expression.operation == paBinOp_Mult) {
    return MultiplyBits(bits, right);
  }
  if (expression.operation == paBinOp_Minus) {
    Negate(right);
  }
  AddBits(bits, right);
  return bits;
}

}  // namespace

auto EvaluateIntegral(const IntegralExpression& expression, size_t contextWidth)
    -> std::optional<IntegralValue> {
  const auto width = std::max(contextWidth, expression.width);
  const bool isSigned = expression.value.isSigned;
  auto bits = EvaluateBits(expression, width, isSigned);
  if (bits.empty()) {
    return {};
  }
  return IntegralValue{std::move(bits), isSigned};
}

auto EvaluateIntegral(const SL::FileContent* file, SL::NodeId node,
                      const ConstantLookup& lookup, size_t contextWidth)
    -> std::optional<IntegralValue> {
  const auto expression = ParseIntegral(file, node, lookup);
  return expression ? EvaluateIntegral(*expression, contextWidth)
                    : std::nullopt;
}

auto NumericSignature(IntegralValue value, std::optional<size_t> indexWidth)
    -> KeySignature {
  const bool negative = value.isSigned && value.bits.back() == '1';
  if (indexWidth) {
    value.bits.resize(*indexWidth, negative ? '1' : '0');
  } else if (negative) {
    Negate(value.bits);
  }
  while (!value.bits.empty() && value.bits.back() == '0') {
    value.bits.pop_back();
  }
  return {{SL::VObjectType::paConstant_expression,
           (!indexWidth && negative ? "-" : "+") + value.bits}};
}

auto SmallInteger(const IntegralValue& value) -> std::optional<int> {
  const bool negative = value.isSigned && value.bits.back() == '1';
  auto magnitude = value.bits;
  if (negative) {
    Negate(magnitude);
  }
  std::ranges::reverse(magnitude);
  std::uint32_t result = 0;
  if (UHDM::NumUtils::parseBinary(magnitude, &result) !=
          std::to_address(magnitude.end()) ||
      result >= kMaximumWidth) {
    return {};
  }
  return negative ? -static_cast<int>(result) : static_cast<int>(result);
}

}  // namespace ln0813::detail
