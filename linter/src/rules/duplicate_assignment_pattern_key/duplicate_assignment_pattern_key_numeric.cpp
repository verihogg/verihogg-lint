#include "duplicate_assignment_pattern_key_numeric.h"

#include <Surelog/Design/FileContent.h>
#include <Surelog/Expression/Value.h>
#include <uhdm/NumUtils.h>

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <charconv>
#include <cstdint>
#include <limits>
#include <memory>
#include <ranges>
#include <system_error>
#include <utility>

namespace ln0813::detail {
namespace {
using Word = std::uint64_t;
using BinaryOperation = void (SL::SValue::*)(const SL::Value*,
                                             const SL::Value*);
constexpr auto kWordWidth = std::numeric_limits<Word>::digits;
using WordBits = std::bitset<kWordWidth>;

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

auto ScalarOperation(SL::VObjectType operation) -> BinaryOperation {
  using enum SL::VObjectType;
  switch (operation) {
    case paBinOp_Plus:
      return &SL::SValue::plus;
    case paBinOp_Minus:
      return &SL::SValue::minus;
    case paBinOp_Mult:
      return &SL::SValue::mult;
    case paBinOp_Div:
      return &SL::SValue::div;
    case paBinOp_Percent:
      return &SL::SValue::mod;
    case paBinOp_BitwAnd:
      return &SL::SValue::bitwAnd;
    case paBinOp_BitwOr:
      return &SL::SValue::bitwOr;
    case paBinOp_BitwXor:
      return &SL::SValue::bitwXor;
    default:
      return nullptr;
  }
}

auto RightHasOwnWidth(SL::VObjectType operation) -> bool {
  return IsShift(operation) || operation == SL::VObjectType::paBinOp_MultMult;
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
  const bool selfDeterminedRight = RightHasOwnWidth(operation);
  if (!selfDeterminedRight && ScalarOperation(operation) == nullptr) {
    return {};
  }
  auto left = ParseIntegral(file, first, lookup);
  auto right = ParseIntegral(file, third, lookup);
  if (!left || !right) {
    return {};
  }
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
auto ReadWord(std::string_view bits) -> Word {
  std::string spelling(bits.rbegin(), bits.rend());
  Word result = 0;
  // This receives validated binary digits with a proven scalar width.
  (void)UHDM::NumUtils::parseBinary(spelling, &result);
  return result;
}

auto LowBits(WordBits word, size_t width) -> std::string {
  auto bits = word.to_string();
  std::ranges::reverse(bits);
  bits.resize(width);
  return bits;
}

auto SignExtend(Word word, size_t width) -> Word {
  if (width < kWordWidth && ((word >> (width - 1)) & 1U) != 0) {
    return word | (~Word{0} << width);
  }
  return word;
}

auto Apply(BinaryOperation operation, Word lhs, Word rhs) -> Word {
  const SL::SValue left(lhs), right(rhs);
  SL::SValue result;
  (result.*operation)(&left, &right);
  return result.getValueUL();
}

auto Divide(BinaryOperation operation, Word lhs, Word rhs, size_t width,
            bool isSigned, bool remainder) -> std::optional<Word> {
  if (rhs == 0) {
    return {};
  }
  const bool lhsNegative = isSigned && (lhs >> (width - 1)) != 0;
  const bool rhsNegative = isSigned && (rhs >> (width - 1)) != 0;
  // Unsigned magnitudes also handle the most negative signed word.
  const auto dividend = lhsNegative ? Word{0} - SignExtend(lhs, width) : lhs;
  const auto divisor = rhsNegative ? Word{0} - SignExtend(rhs, width) : rhs;
  const auto result = Apply(operation, dividend, divisor);
  const bool negative = remainder ? lhsNegative : lhsNegative != rhsNegative;
  return negative ? Word{0} - result : result;
}

auto Shift(Word lhs, Word count, size_t width, SL::VObjectType operation,
           bool isSigned) -> Word {
  using enum SL::VObjectType;
  const bool fill = operation == paBinOp_ArithShiftRight && isSigned &&
                    (lhs >> (width - 1)) != 0;
  if (count >= width) {
    return fill ? ~Word{0} : Word{0};
  }
  if (operation == paBinOp_ShiftLeft || operation == paBinOp_ArithShiftLeft) {
    return Apply(&SL::SValue::shiftLeft, lhs, count);
  }
  if (fill && count != 0) {
    return Apply(&SL::SValue::shiftRight, SignExtend(lhs, width), count) |
           (~Word{0} << (kWordWidth - count));
  }
  return Apply(&SL::SValue::shiftRight, lhs, count);
}

auto Power(Word base, std::string_view exponentBits, bool exponentSigned,
           bool negativeOne) -> std::optional<Word> {
  auto exponent = ReadWord(exponentBits.substr(0, kWordWidth));
  if (exponentSigned && exponentBits.back() == '1') {
    if (base == 0) {
      return {};
    }
    if (negativeOne && (exponent & 1U) != 0) {
      return ~Word{0};
    }
    return base == 1 || negativeOne ? Word{1} : Word{0};
  }

  // Multiply modulo 2^64 to keep integer powers exact.
  // @sa SURELOG::SValue::power, which computes powers in floating point.
  Word result = 1;
  for (; exponent != 0; exponent >>= 1U) {
    if ((exponent & 1U) != 0) {
      result = Apply(&SL::SValue::mult, result, base);
    }
    base = Apply(&SL::SValue::mult, base, base);
  }
  return result;
}

auto FoldOperation(SL::VObjectType operation, std::string_view left,
                   const IntegralValue& rightOperand, bool isSigned)
    -> std::optional<Word> {
  using enum SL::VObjectType;
  const auto width = left.size();
  const auto lhs = ReadWord(left);
  const auto rhsBits = std::string_view(rightOperand.bits);
  const bool highBits = rhsBits.find('1', kWordWidth) != std::string_view::npos;
  if (IsShift(operation)) {
    const auto rhs = highBits ? width : ReadWord(rhsBits.substr(0, kWordWidth));
    return Shift(lhs, rhs, width, operation, isSigned);
  }
  if (highBits) {
    return {};  // The exponent cannot be represented as one word.
  }
  if (operation == paBinOp_MultMult) {
    return Power(lhs, rhsBits, rightOperand.isSigned,
                 isSigned && SignExtend(lhs, width) == ~Word{0});
  }
  const auto scalar = ScalarOperation(operation);
  assert(scalar != nullptr);  // ParseIntegral rejects unsupported operators.
  const auto rhs = ReadWord(rhsBits);
  if (operation == paBinOp_Div || operation == paBinOp_Percent) {
    return Divide(scalar, lhs, rhs, width, isSigned,
                  operation == paBinOp_Percent);
  }
  return Apply(scalar, lhs, rhs);
}

/// Propagate evaluation width to operands that inherit it.
/// @sa SURELOG::ExprBuilder::evalExpr, which does not take the index width.
auto EvaluateBits(const IntegralExpression& expression, size_t width,
                  bool isSigned) -> std::string {
  using enum SL::VObjectType;
  if (expression.operands.empty()) {
    auto bits = expression.value.bits;
    bits.resize(width, expression.fillsContext || isSigned ? bits.back() : '0');
    return bits;
  }
  if (width > kWordWidth) {
    return {};  // Use structural comparison for wider operations.
  }

  auto left = EvaluateBits(expression.operands.front(), width, isSigned);
  if (left.empty()) {
    return {};
  }
  if (expression.operands.size() == 1) {
    if (expression.operation == paUnary_Minus) {
      Negate(left);
    }
    return left;
  }
  const auto& rightOperand = expression.operands.back();
  const auto operation = expression.operation;
  const bool usesOwnWidth = RightHasOwnWidth(operation);
  const bool rightSigned =
      usesOwnWidth ? rightOperand.value.isSigned : isSigned;
  auto right = EvaluateBits(
      rightOperand, usesOwnWidth ? rightOperand.width : width, rightSigned);
  if (right.empty()) {
    return {};
  }
  const auto word =
      FoldOperation(operation, left, {std::move(right), rightSigned}, isSigned);
  return word ? LowBits(WordBits{*word}, width) : std::string{};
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
