#include "rules/duplicate_assignment_pattern_key.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Library/Library.h>
#include <Surelog/Package/Package.h>
#include <Surelog/SourceCompile/VObjectTypes.h>
#include <Surelog/Testbench/TypeDef.h>
#include <uhdm/VpiListener.h>
#include <uhdm/assignment.h>
#include <uhdm/module_inst.h>
#include <uhdm/operation.h>
#include <uhdm/ref_obj.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {
using KeySignature = std::vector<std::pair<SL::VObjectType, std::string>>;

void AppendKeySignature(const SL::FileContent* fileContent, SL::NodeId node,
                        KeySignature& signature) {
  signature.emplace_back(fileContent->Type(node), fileContent->SymName(node));
  for (auto child = fileContent->Child(node); child;
       child = fileContent->Sibling(child)) {
    AppendKeySignature(fileContent, child, signature);
  }
  signature.emplace_back(SL::VObjectType::slNoType, "");
}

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

void Negate(std::string& bits) {
  bool carry = true;
  for (auto& bit : bits) {
    const bool inverted = bit == '0';
    bit = inverted != carry ? '1' : '0';
    carry = inverted && carry;
  }
}

auto ParseLiteral(std::string spelling) -> std::optional<IntegralValue> {
  std::erase(spelling, '_');
  const auto apostrophe = spelling.find('\'');
  const auto text = std::string_view(spelling);
  auto digits = text;
  size_t width = 0;
  constexpr unsigned kDecimalRadix = 10;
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
    constexpr std::array kRadices{2U, 8U, 10U, 16U};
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

  std::string bits;
  for (const auto digit : digits) {
    constexpr std::string_view kDigits = "0123456789abcdef";
    constexpr std::string_view kUppercase = "ABCDEF";
    const auto upper = kUppercase.find(digit);
    auto value = upper == std::string_view::npos ? kDigits.find(digit)
                                                 : kDecimalRadix + upper;
    if (value == std::string_view::npos) {
      return {};
    }
    if (value >= radix) {
      return {};
    }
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

using LocalValues = std::map<std::string_view, IntegralValue>;
using PackageLookup = std::function<const LocalValues*(std::string_view)>;

struct IntegralExpression {
  IntegralValue value;
  SL::VObjectType operation = SL::VObjectType::slNoType;
  std::vector<IntegralExpression> operands;
  size_t width;
  bool fillsContext = false;
};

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

auto SmallInteger(const IntegralValue& value) -> std::optional<int>;

auto EvaluateIntegral(const SL::FileContent* file, SL::NodeId node,
                      const LocalValues& values, size_t contextWidth = 0,
                      const PackageLookup& packages = {})
    -> std::optional<IntegralValue>;

auto ParseConstantReference(const SL::FileContent* file, SL::NodeId first,
                            const LocalValues& values,
                            const PackageLookup& packages)
    -> std::optional<IntegralExpression> {
  using enum SL::VObjectType;
  const auto* bindings = &values;
  auto name = first;
  if (file->Type(first) == paPackage_scope) {
    const auto package = file->Child(first);
    if (!package || file->Type(package) != slStringConst ||
        file->Sibling(package)) {
      return {};
    }
    bindings = packages ? packages(file->SymName(package)) : nullptr;
    if (!bindings) {
      return {};
    }
    name = file->Sibling(first);
  }
  if (!name || file->Type(name) != slStringConst) {
    return {};
  }
  const auto found = bindings->find(file->SymName(name));
  if (found == bindings->end()) {
    return {};
  }
  const auto& value = found->second;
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
  const auto subscript =
      EvaluateIntegral(file, expression, values, 0, packages);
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

auto ParseIntegral(const SL::FileContent* file, SL::NodeId node,
                   const LocalValues& values, const PackageLookup& packages)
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
    return ParseConstantReference(file, node, values, packages);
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
    return ParseIntegral(file, first, values, packages);
  }
  if (type == paConstant_primary &&
      (file->Type(first) == paPackage_scope ||
       (file->Type(first) == slStringConst &&
        file->Type(second) == paConstant_select))) {
    return ParseConstantReference(file, first, values, packages);
  }
  const auto third = file->Sibling(second);
  if (!third && (file->Type(first) == paUnary_Minus ||
                 file->Type(first) == paUnary_Plus)) {
    auto operand = ParseIntegral(file, second, values, packages);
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
  auto left = ParseIntegral(file, first, values, packages);
  auto right = ParseIntegral(file, third, values, packages);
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
                      const LocalValues& values, size_t contextWidth,
                      const PackageLookup& packages)
    -> std::optional<IntegralValue> {
  const auto expression = ParseIntegral(file, node, values, packages);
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

// Both parent walks collect named blocks from the innermost out.
using BlockIdentity =
    std::tuple<std::string_view, std::filesystem::path, unsigned, unsigned>;
using BlockChain = std::vector<BlockIdentity>;
using ScopedLocation = std::tuple<std::string, BlockChain,
                                  std::filesystem::path, unsigned, unsigned>;

auto SourcePath(std::string_view path) -> std::filesystem::path {
  std::error_code error;
  auto canonical = std::filesystem::weakly_canonical(path, error);
  return error ? std::filesystem::path(path).lexically_normal() : canonical;
}

auto EnclosingModule(const SL::FileContent* file, SL::NodeId node)
    -> SL::NodeId {
  while (node && file->Type(node) != SL::VObjectType::paModule_declaration) {
    node = file->Parent(node);
  }
  return node;
}

auto ModuleDefinitionName(const SL::FileContent* file, SL::NodeId module)
    -> std::string {
  using enum SL::VObjectType;
  if (!module || file->getLibrary() == nullptr) {
    return {};
  }
  const auto header = file->Child(module);
  if (!header || (file->Type(header) != paModule_ansi_header &&
                  file->Type(header) != paModule_nonansi_header)) {
    return {};
  }
  const auto keyword = file->Child(header);
  const auto name = keyword ? file->Sibling(keyword) : SL::NodeId{};
  if (!name || file->Type(name) != slStringConst) {
    return {};
  }
  return std::string(file->getLibrary()->getName()) + "@" +
         std::string(file->SymName(name));
}

auto AstBlocks(const SL::FileContent* file, SL::NodeId pattern) -> BlockChain {
  using enum SL::VObjectType;
  BlockChain blocks;
  for (auto node = file->Parent(pattern);
       node && file->Type(node) != paModule_declaration;
       node = file->Parent(node)) {
    const auto type = file->Type(node);
    if (type == paSeq_block || type == paPar_block) {
      const auto name = file->Child(node);
      if (name && file->Type(name) == slStringConst) {
        blocks.emplace_back(file->SymName(name), std::filesystem::path{}, 0, 0);
      } else {
        const auto path =
            SL::FileSystem::getInstance()->toPath(file->getFileId(node));
        blocks.emplace_back(std::string_view{}, SourcePath(path),
                            file->Line(node), file->Column(node));
      }
    }
  }
  return blocks;
}

auto AstLocation(const SL::FileContent* file, SL::NodeId node)
    -> ScopedLocation {
  const auto path =
      SL::FileSystem::getInstance()->toPath(file->getFileId(node));
  return {ModuleDefinitionName(file, EnclosingModule(file, node)),
          AstBlocks(file, node), SourcePath(path), file->Line(node),
          file->Column(node)};
}

auto UhdmLocation(const UHDM::any& node) -> std::optional<ScopedLocation> {
  if (node.VpiFile().empty()) {
    return {};
  }
  BlockChain blocks;
  const UHDM::any* owner = node.VpiParent();
  while (owner != nullptr && owner->VpiType() != vpiModule) {
    if (owner->VpiType() == vpiNamedBegin || owner->VpiType() == vpiNamedFork) {
      blocks.emplace_back(owner->VpiName(), std::filesystem::path{}, 0, 0);
    } else if (owner->VpiType() == vpiBegin || owner->VpiType() == vpiFork) {
      blocks.emplace_back(std::string_view{}, SourcePath(owner->VpiFile()),
                          owner->VpiLineNo(), owner->VpiColumnNo());
    }
    owner = owner->VpiParent();
  }
  const auto* module = any_cast<const UHDM::module_inst*>(owner);
  if (module == nullptr || module->VpiDefName().empty()) {
    return {};
  }
  // Two expansions can have the same physical file and source position.
  return ScopedLocation{std::string(module->VpiDefName()), std::move(blocks),
                        SourcePath(node.VpiFile()), node.VpiLineNo(),
                        node.VpiColumnNo()};
}

class PatternContexts : public UHDM::VpiListener {
 public:
  void enterOperation(const UHDM::operation* operation,
                      vpiHandle /*handle*/) override {
    if (operation->VpiOpType() != vpiAssignmentPatternOp) {
      return;
    }
    const auto location = UhdmLocation(*operation);
    if (!location) {
      return;
    }
    auto [entry, inserted] = patterns.try_emplace(*location, operation);
    if (!inserted && entry->second != operation) {
      entry->second = nullptr;
    }
  }

  void enterAssignment(const UHDM::assignment* assignment,
                       vpiHandle /*handle*/) override {
    const auto* pattern = any_cast<const UHDM::operation*>(assignment->Rhs());
    const auto* reference = any_cast<const UHDM::ref_obj*>(assignment->Lhs());
    if (pattern == nullptr || pattern->VpiOpType() != vpiAssignmentPatternOp ||
        reference == nullptr) {
      return;
    }
    if (const auto* target = reference->Actual_group()) {
      auto [entry, inserted] = targets.try_emplace(pattern, target);
      if (!inserted && entry->second != target) {
        entry->second = nullptr;
      }
    }
  }

  std::map<ScopedLocation, const UHDM::operation*> patterns;
  std::map<const UHDM::operation*, const UHDM::any*> targets;
};
struct PatternTarget {
  SL::NodeId declaration;
  size_t nested = 0;
  SL::NodeId explicitType = {};
};

auto AnsiPortName(const SL::FileContent* file, SL::NodeId port) -> SL::NodeId {
  using enum SL::VObjectType;
  const auto header = file->Child(port);
  const auto name = header ? file->Sibling(header) : SL::NodeId{};
  return header &&
                 (file->Type(header) == paNet_port_header ||
                  file->Type(header) == paVariable_port_header) &&
                 name && file->Type(name) == slStringConst
             ? name
             : SL::NodeId{};
}

auto IsPortName(const SL::FileContent* file, SL::NodeId name) -> bool {
  using enum SL::VObjectType;
  if (!name || file->Type(name) != slStringConst) {
    return false;
  }
  const auto parent = file->Parent(name);
  return parent && ((file->Type(parent) == paAnsi_port_declaration &&
                     AnsiPortName(file, parent) == name) ||
                    file->Type(parent) == paList_of_port_identifiers ||
                    file->Type(parent) == paList_of_variable_port_identifiers);
}

auto PortTypeNode(const SL::FileContent* file, SL::NodeId name) -> SL::NodeId {
  using enum SL::VObjectType;
  const auto declaration = file->Parent(name);
  if (file->Type(declaration) != paAnsi_port_declaration) {
    const auto owner = file->Parent(declaration);
    const auto types =
        file->sl_collect_all(file->Child(owner), paData_type_or_implicit);
    return types.size() == 1 ? types.front() : SL::NodeId{};
  }
  SL::NodeId inheritedType;
  const auto ports = file->Parent(declaration);
  for (auto port = file->Child(ports); port; port = file->Sibling(port)) {
    const auto header = file->Child(port);
    if (!AnsiPortName(file, port)) {
      inheritedType = {};
    } else {
      const auto types = file->sl_collect_all(header, paData_type_or_implicit);
      const auto type = types.size() == 1 ? types.front() : SL::NodeId{};
      const auto headerChild = file->Child(header);
      // A comma-only port has an empty net header even after a var port.
      // Explicit direction/net/var/type syntax starts a new header instead.
      const bool inherits =
          type && !file->Child(type) &&
          file->Type(header) == paNet_port_header && headerChild &&
          file->Type(headerChild) == paNet_port_type &&
          !file->Sibling(headerChild) && file->Child(headerChild) == type &&
          !file->Sibling(type);
      if (!inherits) {
        inheritedType = type;
      }
    }
    if (port == declaration) {
      return inheritedType;
    }
  }
  return {};
}

auto TypedPatternBody(const SL::FileContent* file, SL::NodeId cast)
    -> SL::NodeId {
  using enum SL::VObjectType;
  if (!cast || file->Type(cast) != paCast) {
    return {};
  }
  const auto type = file->Child(cast);
  const auto body = type ? file->Sibling(type) : SL::NodeId{};
  return type && file->Type(type) == paCasting_type && body &&
                 file->Type(body) == paConcatenation && !file->Sibling(body)
             ? body
             : SL::NodeId{};
}

auto SmallInteger(const IntegralValue& value) -> std::optional<int> {
  const bool negative = value.isSigned && value.bits.back() == '1';
  auto magnitude = value.bits;
  if (negative) {
    Negate(magnitude);
  }
  int result = 0;
  for (const auto bit : magnitude | std::views::reverse) {
    result = result * 2 + (bit == '1' ? 1 : 0);
    if (result >= static_cast<int>(kMaximumWidth)) {
      return {};
    }
  }
  return negative ? -result : result;
}

struct IntegralTypeInfo {
  size_t width;
  bool isSigned;
  int rightBound;
  bool ascending = false;
  size_t dimensions = 0;
};

auto PackedDimensions(const SL::FileContent* file, SL::NodeId modifier,
                      IntegralTypeInfo result, const LocalValues& values,
                      const PackageLookup& packages)
    -> std::optional<IntegralTypeInfo> {
  using enum SL::VObjectType;
  for (; modifier; modifier = file->Sibling(modifier)) {
    if (file->Type(modifier) != paPacked_dimension) {
      return {};
    }
    const auto range = file->Child(modifier);
    if (!range || file->Type(range) != paConstant_range) {
      return {};
    }
    const auto left = file->Child(range);
    const auto right = left ? file->Sibling(left) : SL::NodeId{};
    const auto leftValue = EvaluateIntegral(file, left, values, 0, packages);
    const auto rightValue = EvaluateIntegral(file, right, values, 0, packages);
    const auto first = leftValue ? SmallInteger(*leftValue) : std::nullopt;
    const auto last = rightValue ? SmallInteger(*rightValue) : std::nullopt;
    if (!first || !last) {
      return {};
    }
    const auto dimensionWidth =
        static_cast<size_t>(std::max(*first, *last) - std::min(*first, *last)) +
        1;
    if (dimensionWidth > kMaximumWidth / result.width) {
      return {};
    }
    result.width *= dimensionWidth;
    result.rightBound = *last;
    result.ascending = *first < *last;
    ++result.dimensions;
  }
  return result;
}

auto IntegralType(const SL::FileContent* file, SL::NodeId type,
                  const LocalValues& values, const PackageLookup& packages)
    -> std::optional<IntegralTypeInfo> {
  using enum SL::VObjectType;
  if (!type) {
    return {};
  }
  if (file->Type(type) == paData_type_or_implicit) {
    auto child = file->Child(type);
    if (!child) {
      return {};
    }
    if (file->Type(child) == paData_type) {
      type = child;
    } else {
      bool isSigned = false;
      if (file->Type(child) == paSigning_Signed ||
          file->Type(child) == paSigning_Unsigned) {
        isSigned = file->Type(child) == paSigning_Signed;
        child = file->Sibling(child);
      }
      if (!child) {
        // A sign-only declaration derives its width from the initializer.
        return IntegralTypeInfo{0, isSigned, 0, false, 1};
      }
      return PackedDimensions(file, child, {1, isSigned, 0}, values, packages);
    }
  }
  if (!type) {
    return {};
  }
  const bool wrapped = file->Type(type) == paData_type;
  const auto base = wrapped ? file->Child(type) : type;
  if (!base) {
    return {};
  }
  constexpr size_t kByteWidth = 8;
  constexpr size_t kShortWidth = 16;
  constexpr size_t kLongWidth = 64;
  size_t width = 1;
  bool isSigned = true;
  switch (file->Type(base)) {
    case paIntegerAtomType_Byte:
      width = kByteWidth;
      break;
    case paIntegerAtomType_Shortint:
      width = kShortWidth;
      break;
    case paIntegerAtomType_Int:
    case paIntegerAtomType_Integer:
      width = kMinimumUnsizedWidth;
      break;
    case paIntegerAtomType_LongInt:
      width = kLongWidth;
      break;
    case paIntegerAtomType_Time:
      width = kLongWidth;
      isSigned = false;
      break;
    case paIntVec_TypeBit:
    case paIntVec_TypeLogic:
    case paIntVec_TypeReg:
      isSigned = false;
      break;
    default:
      return {};
  }
  const bool atom = file->Type(base) != paIntVec_TypeBit &&
                    file->Type(base) != paIntVec_TypeLogic &&
                    file->Type(base) != paIntVec_TypeReg;
  auto modifier = wrapped ? file->Sibling(base) : SL::NodeId{};
  if (modifier && (file->Type(modifier) == paSigning_Signed ||
                   file->Type(modifier) == paSigning_Unsigned)) {
    isSigned = file->Type(modifier) == paSigning_Signed;
    modifier = file->Sibling(modifier);
  }
  IntegralTypeInfo result{width, isSigned, 0, false, atom ? size_t{1} : 0};
  return PackedDimensions(file, modifier, result, values, packages);
}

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

auto ReadIndexTypeReference(const SL::FileContent* file, SL::NodeId node)
    -> IndexTypeReference {
  using enum SL::VObjectType;
  while (node) {
    const auto type = file->Type(node);
    if (type == slStringConst) {
      return {{}, file->SymName(node)};
    }
    if (type == paPackage_scope || type == paClass_scope) {
      auto package = file->Child(node);
      if (type == paClass_scope && package &&
          file->Type(package) == paClass_type && !file->Sibling(package)) {
        package = file->Child(package);
      }
      const auto name = file->Sibling(node);
      if (!package || file->Type(package) != slStringConst ||
          file->Sibling(package) || !name ||
          file->Type(name) != slStringConst) {
        return {};
      }
      if (const auto select = file->Sibling(name)) {
        const auto bit = file->Child(select);
        if (file->Type(select) != paConstant_select || file->Sibling(select) ||
            !bit || file->Type(bit) != paConstant_bit_select ||
            file->Child(bit) || file->Sibling(bit)) {
          return {};
        }
      }
      return {file->SymName(package), file->SymName(name)};
    }
    switch (type) {
      case paData_type:
      case paData_type_or_implicit:
      case paCasting_type:
      case paSimple_type:
      case paPs_type_identifier:
      case paInteger_type:
      case paConstant_param_expression:
      case paConstant_mintypmax_expression:
      case paConstant_expression:
      case paConstant_primary:
      case paPrimary_literal:
        break;
      default:
        return {};
    }
    const auto child = file->Child(node);
    if (!child ||
        (file->Sibling(child) && file->Type(child) != paPackage_scope &&
         file->Type(child) != paClass_scope)) {
      return {};
    }
    node = child;
  }
  return {};
}

// Stop at scopes whose bindings are not represented by this lookup.
auto LexicalScope(const SL::FileContent* file, SL::NodeId child) -> SL::NodeId {
  using enum SL::VObjectType;
  if (file->Type(child) == paPackage_declaration) {
    return {};  // Compilation-unit declarations are not visible in packages.
  }
  for (auto node = file->Parent(child); node; node = file->Parent(node)) {
    switch (file->Type(node)) {
      case paSource_text:
      case paModule_declaration:
      case paPackage_declaration:
      case paSeq_block:
      case paPar_block:
        return node;
      case paFunction_declaration:
      case paTask_declaration:
      case paLoop_generate_construct:
      case paConditional_generate_construct:
      case paGenerate_region:
      case paGenerate_begin_end_block:
      case paClass_declaration:
      case paInterface_class_declaration:
      case paInterface_declaration:
      case paProgram_declaration:
      case paChecker_declaration:
        return {};
      case paLoop_statement:
        for (auto part = file->Child(node); part; part = file->Sibling(part)) {
          if (file->Type(part) == paFor_initialization ||
              file->Type(part) == paFOREACH ||
              file->Type(part) == paLoop_variables) {
            return {};
          }
        }
        break;
      default:
        break;
    }
  }
  return {};
}

constexpr std::array kScopedDeclarations{
    SL::VObjectType::paVariable_decl_assignment,
    SL::VObjectType::paNet_decl_assignment,
    SL::VObjectType::paEnum_name_declaration,
    SL::VObjectType::paType_declaration,
    SL::VObjectType::paParam_assignment,
    SL::VObjectType::paClass_declaration,
    SL::VObjectType::paInterface_class_declaration};

auto DeclarationName(const SL::FileContent* file, SL::NodeId declaration)
    -> SL::NodeId {
  using enum SL::VObjectType;
  auto name = file->Child(declaration);
  if (name && file->Type(declaration) == paType_declaration) {
    name = file->Sibling(name);
  } else if (file->Type(declaration) == paClass_declaration ||
             file->Type(declaration) == paInterface_class_declaration) {
    while (name && file->Type(name) != slStringConst) {
      name = file->Sibling(name);
    }
  }
  return name && file->Type(name) == SL::VObjectType::slStringConst
             ? name
             : SL::NodeId{};
}

auto IsTypeDeclaration(const SL::FileContent* file, SL::NodeId declaration)
    -> bool {
  using enum SL::VObjectType;
  const auto kind = file->Type(declaration);
  if (kind == paType_declaration || kind == paClass_declaration ||
      kind == paInterface_class_declaration) {
    return true;
  }
  // Short parameter-port declarations have no Param_assignment wrapper.
  // Their identifiers are direct children of List_of_type_assignments.
  if (kind == slStringConst) {
    const auto parent = file->Parent(declaration);
    return parent && file->Type(parent) == paList_of_type_assignments;
  }
  if (kind != paParam_assignment) {
    return false;
  }
  auto owner = file->Parent(declaration);
  while (owner && file->Type(owner) == paList_of_param_assignments) {
    owner = file->Parent(owner);
  }
  const auto keyword = owner ? file->Child(owner) : SL::NodeId{};
  return owner &&
         (file->Type(owner) == paParameter_declaration ||
          file->Type(owner) == paLocal_parameter_declaration) &&
         keyword && file->Type(keyword) == paTYPE;
}

auto ParameterOwner(const SL::FileContent* file, SL::NodeId declaration)
    -> SL::NodeId {
  const auto list = file->Parent(declaration);
  return list ? file->Parent(list) : SL::NodeId{};
}

auto IsLocalParameter(const SL::FileContent* file, SL::NodeId declaration)
    -> bool {
  using enum SL::VObjectType;
  const auto owner = ParameterOwner(file, declaration);
  if (!owner) {
    return false;
  }
  if (file->Type(owner) == paLocal_parameter_declaration) {
    return true;
  }
  if (file->Type(owner) == paParameter_declaration) {
    const auto parent = file->Parent(owner);
    if (parent && file->Type(parent) == paParameter_port_declaration) {
      return false;
    }
    const auto scope = LexicalScope(file, declaration);
    if (!scope) {
      return false;
    }
    if (file->Type(scope) != paModule_declaration) {
      return true;
    }
    // A parameter port list makes body parameters local, including #().
    const auto header = file->Child(scope);
    return header &&
           !file->sl_collect_all(header, paParameter_port_list).empty();
  }
  if (file->Type(owner) != paParameter_port_declaration) {
    return false;
  }
  bool local = false;
  const auto ports = file->Parent(owner);
  for (auto port = ports ? file->Child(ports) : SL::NodeId{}; port;
       port = file->Sibling(port)) {
    const auto child = file->Child(port);
    if (child && file->Type(child) == paLocal_parameter_declaration) {
      local = true;
    } else if (child && file->Type(child) == paParameter_declaration) {
      local = false;
    }
    if (port == owner) {
      return local;
    }
  }
  return false;
}

auto FindIndexPackage(std::span<const SL::FileContent* const> sourceFiles,
                      std::string_view name) -> const SL::Package* {
  const SL::Package* result = nullptr;
  for (const auto* file : sourceFiles) {
    if (file == nullptr) {
      continue;
    }
    for (const auto& [registeredName, package] :
         file->getPackageDefinitions()) {
      const auto* library = file->getLibrary();
      if (registeredName != name &&
          (library == nullptr ||
           registeredName !=
               std::string(library->getName()) + "@" + std::string(name))) {
        continue;
      }
      if (result != nullptr && result != package) {
        return nullptr;
      }
      result = package;
    }
  }
  return result;
}

auto ImportedName(const SL::FileContent* file, SL::NodeId import)
    -> std::optional<std::string_view> {
  const auto package = file->Child(import);
  const auto name = package ? file->Sibling(package) : SL::NodeId{};
  if (name && file->Type(name) == SL::VObjectType::slStringConst &&
      !file->Sibling(name)) {
    return file->SymName(name);
  }
  return {};
}

class Declarations {
 public:
  explicit Declarations(std::span<const SL::FileContent* const> files)
      : files_(files) {
    using enum SL::VObjectType;
    for (const auto* file : files_) {
      if (!file || !file->getRootNode()) {
        continue;
      }
      // Source coordinates repeat across includes and macro expansions.
      // Preorder follows the expanded AST, so each occurrence has its own
      // logical declaration point even when its physical position is shared.
      std::vector<SL::NodeId> pending{file->getRootNode()};
      while (!pending.empty()) {
        const auto node = pending.back();
        pending.pop_back();
        order_.emplace(Site{file, node}, order_.size());
        if (const auto sibling = file->Sibling(node)) {
          pending.push_back(sibling);
        }
        if (const auto child = file->Child(node)) {
          pending.push_back(child);
        }
      }
      const auto atCompilationUnit = [file](SL::NodeId node) {
        // Only declaration wrappers may separate a unit item from Source_text.
        // An unsupported lexical scope is not the compilation-unit scope.
        for (auto parent = file->Parent(node); parent;
             parent = file->Parent(parent)) {
          switch (file->Type(parent)) {
            case paData_declaration:
            case paList_of_param_assignments:
            case paParameter_declaration:
            case paLocal_parameter_declaration:
            case paPackage_import_declaration:
            case paPackage_or_generate_item_declaration:
            case paPackage_item:
              break;
            case paDescription: {
              const auto source = file->Parent(parent);
              return source && file->Type(source) == paSource_text;
            }
            default:
              return false;
          }
        }
        return false;
      };
      for (const auto kind :
           {paClass_declaration, paInterface_class_declaration,
            paType_declaration, paParam_assignment}) {
        for (const auto declaration :
             file->sl_collect_all(file->getRootNode(), kind)) {
          if (atCompilationUnit(declaration) &&
              IsTypeDeclaration(file, declaration)) {
            if (const auto name = DeclarationName(file, declaration)) {
              unitDeclarations_.emplace_back(file, name);
            }
          }
        }
      }
      for (const auto import :
           file->sl_collect_all(file->getRootNode(), paPackage_import_item)) {
        if (!atCompilationUnit(import)) {
          continue;
        }
        if (const auto name = ImportedName(file, import)) {
          unitDeclarations_.emplace_back(file,
                                         file->Sibling(file->Child(import)));
        } else {
          unitWildcardImports_.emplace_back(file, import);
        }
      }
      for (const auto package :
           file->sl_collect_all(file->getRootNode(), paPackage_declaration)) {
        const auto keyword = file->Child(package);
        const auto name = keyword ? file->Sibling(keyword) : SL::NodeId{};
        if (!name || file->Type(name) != slStringConst) {
          continue;
        }
        auto [entry, unique] =
            packageSites_.try_emplace(file->SymName(name), file, package);
        if (!unique) {
          entry->second = {};
        }
      }
    }
  }

  auto Find(const SL::FileContent* file, SL::NodeId use, std::string_view name)
      -> SL::NodeId {
    using enum SL::VObjectType;
    for (auto scope = LexicalScope(file, use); scope;
         scope = LexicalScope(file, scope)) {
      const auto& declarations = BindingsAt(file, scope, use);
      if (const auto entry = declarations.find(name);
          entry != declarations.end()) {
        return entry->second;
      }
      if (HasImport(file, scope, use, name) ||
          EnumMayHide(file, scope, name, use)) {
        return {};
      }
    }
    return {};
  }

  auto ResolveType(const SL::FileContent* file, SL::NodeId node)
      -> std::optional<IntegralTypeInfo> {
    auto type = ResolveArrayType(file, node);
    return type.dimensions.empty() ? type.integral : std::nullopt;
  }

  auto ResolveArrayType(const SL::FileContent* file, SL::NodeId node)
      -> ResolvedArrayType {
    using enum SL::VObjectType;
    ResolvedArrayType result;
    if (node && file->Type(node) == paData_type_or_implicit) {
      const auto child = file->Child(node);
      if (child && file->Type(child) == paData_type) {
        node = child;
      }
    }
    std::set<Site> visited;
    while (node && visited.emplace(file, node).second) {
      const auto reference = ReadIndexTypeReference(file, node);
      if (reference.name.empty()) {
        // A bare casting type may wrap a builtin integer atom.
        while (node && (file->Type(node) == paCasting_type ||
                        file->Type(node) == paSimple_type ||
                        file->Type(node) == paInteger_type)) {
          node = file->Child(node);
        }
        result.integral = IntegralType(file, node, ConstantsAt(file, node),
                                       PackageLookupAt(file, node));
        return result;
      }
      SL::NodeId declaration;
      if (reference.package.empty()) {
        declaration = Find(file, node, reference.name);
        if (!declaration) {
          const auto imported = ImportedType(file, node, reference.name);
          if (imported.first) {
            file = imported.first;
            declaration = imported.second;
          }
        }
      } else {
        if (!PackageIsVisible(file, node, reference.package)) {
          return result;
        }
        const auto* package = FindIndexPackage(files_, reference.package);
        const auto* alias =
            package ? package->getTypeDef(reference.name) : nullptr;
        if (alias && !alias->isForwardDeclaration() &&
            alias->getFileContent() && alias->getDefinitionNode()) {
          file = alias->getFileContent();
          declaration = file->Parent(file->Parent(alias->getDefinitionNode()));
        } else {
          const auto site = packageSites_.find(reference.package);
          if (site == packageSites_.end() || !site->second.first) {
            return result;
          }
          const auto [packageFile, scope] = site->second;
          const auto& bindings = InScope(packageFile, scope);
          const auto binding = bindings.find(reference.name);
          if (binding == bindings.end()) {
            return result;
          }
          file = packageFile;
          declaration = binding->second;
        }
      }
      if (!declaration) {
        return result;
      }
      if (file->Type(declaration) == paType_declaration) {
        node = file->Child(declaration);
        const auto name = node ? file->Sibling(node) : SL::NodeId{};
        if (!name || file->Type(node) != paData_type ||
            file->SymName(name) != reference.name) {
          return result;
        }
        for (auto dimension = file->Sibling(name); dimension;
             dimension = file->Sibling(dimension)) {
          if (file->Type(dimension) != paVariable_dimension) {
            return result;
          }
          result.dimensions.push_back({file, dimension});
        }
      } else if (IsTypeDeclaration(file, declaration) &&
                 IsLocalParameter(file, declaration)) {
        const auto name = file->Type(declaration) == slStringConst
                              ? declaration
                              : DeclarationName(file, declaration);
        node = name ? file->Sibling(name) : SL::NodeId{};
        if (node && file->Type(node) == paConstant_param_expression) {
          const auto child = file->Child(node);
          node = child && !file->Sibling(child) ? child : SL::NodeId{};
        }
        if (!node || (file->Type(declaration) == slStringConst &&
                      file->Type(node) != paData_type)) {
          return result;
        }
      } else {
        // A replaceable type parameter has no single known default here.
        return result;
      }
    }
    return result;
  }

  auto IsConstantReference(const SL::FileContent* file, SL::NodeId use,
                           const IndexTypeReference& reference) -> bool {
    if (reference.package.empty()) {
      return ConstantsAt(file, use).contains(reference.name);
    }
    const auto* values = PackageLookupAt(file, use)(reference.package);
    return values && values->contains(reference.name);
  }

  auto ConstantsAt(const SL::FileContent* file, SL::NodeId use)
      -> const LocalValues& {
    const auto scope = LexicalScope(file, use);
    return scope ? Values(file, scope, use) : empty_;
  }

  auto Evaluate(const SL::FileContent* file, SL::NodeId node, size_t width)
      -> std::optional<IntegralValue> {
    return EvaluateIntegral(file, node, ConstantsAt(file, node), width,
                            PackageLookupAt(file, node));
  }

 private:
  using Site = std::pair<const SL::FileContent*, SL::NodeId>;
  using Bindings = std::map<std::string_view, SL::NodeId>;
  // File, lexical scope and reference point identify a visible environment.
  using LookupPoint =
      std::tuple<const SL::FileContent*, SL::NodeId, SL::NodeId>;

  // This ordered relation compares two AST nodes in the same file.
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
  auto Precedes(const SL::FileContent* file, SL::NodeId declaration,
                SL::NodeId use) const -> bool {
    if (!use) {
      return true;  // A completed package exposes all of its own members.
    }
    const auto declared = order_.find({file, declaration});
    const auto used = order_.find({file, use});
    return declared != order_.end() && used != order_.end() &&
           declared->second < used->second;
  }

  auto BindingsAt(const SL::FileContent* file, SL::NodeId scope, SL::NodeId use)
      -> const Bindings& {
    const auto& all = InScope(file, scope);
    if (!use) {
      return all;
    }
    auto [entry, inserted] =
        visibleBindings_.try_emplace(LookupPoint{file, scope, use});
    if (inserted) {
      for (const auto& [name, declaration] : all) {
        const auto identifier =
            declaration &&
                    file->Type(declaration) != SL::VObjectType::slStringConst
                ? DeclarationName(file, declaration)
                : declaration;
        if (!declaration || Precedes(file, identifier, use)) {
          entry->second.emplace(name, declaration);
        }
      }
    }
    return entry->second;
  }

  // Surelog drops generated enum ranges from both AST and UHDM. A base
  // identifier may also introduce numbered names, so do not inherit them.
  auto EnumMayHide(const SL::FileContent* file, SL::NodeId scope,
                   std::string_view name, SL::NodeId use = {}) -> bool {
    return std::ranges::any_of(
        file->sl_collect_all(scope, SL::VObjectType::paEnum_name_declaration),
        [&](auto node) {
          if (LexicalScope(file, node) != scope ||
              !Precedes(file, file->Child(node), use)) {
            return false;
          }
          const auto prefix = file->SymName(file->Child(node));
          if (!name.starts_with(prefix) || name.size() == prefix.size()) {
            return false;
          }
          return std::ranges::all_of(
              name.substr(prefix.size()),
              [](char digit) { return digit >= '0' && digit <= '9'; });
        });
  }

  auto ImportMayBind(const SL::FileContent* file, SL::NodeId import,
                     std::string_view name) -> bool {
    if (const auto imported = ImportedName(file, import)) {
      return *imported == name;
    }
    const auto package = file->Child(import);
    const auto site = packageSites_.find(file->SymName(package));
    if (site == packageSites_.end() || !site->second.first) {
      return true;
    }
    const auto [packageFile, scope] = site->second;
    return InScope(packageFile, scope).contains(name) ||
           EnumMayHide(packageFile, scope, name) ||
           !packageFile
                ->sl_collect_all(scope,
                                 SL::VObjectType::paPackage_import_declaration)
                .empty() ||
           !packageFile
                ->sl_collect_all(scope,
                                 SL::VObjectType::paPackage_export_declaration)
                .empty();
  }

  auto ImportedScope(const SL::FileContent* file, SL::NodeId scope,
                     SL::NodeId use, std::string_view name) -> Site {
    const auto imports =
        file->sl_collect_all(scope, SL::VObjectType::paPackage_import_item);
    const bool hasExplicitImport =
        std::ranges::any_of(imports, [&](const auto import) {
          const auto imported = ImportedName(file, import);
          return LexicalScope(file, import) == scope &&
                 Precedes(file, import, use) && imported && *imported == name;
        });
    Site found{};
    for (const auto import : imports) {
      if (LexicalScope(file, import) != scope || !Precedes(file, import, use)) {
        continue;
      }
      const auto imported = ImportedName(file, import);
      // Explicit imports are declarations. Wildcard candidates participate
      // only when there is no explicit import of this name, in either order.
      if (hasExplicitImport
              ? (!imported || *imported != name)
              : (imported || !ImportMayBind(file, import, name))) {
        continue;
      }
      const auto package = file->Child(import);
      const auto site = packageSites_.find(file->SymName(package));
      if (site == packageSites_.end() || !site->second.first ||
          (found.first && found != site->second)) {
        return {};
      }
      found = site->second;
    }
    if (!found.first) {
      return {};
    }
    return found;
  }

  auto ImportedValue(const SL::FileContent* file, SL::NodeId scope,
                     SL::NodeId use, std::string_view name)
      -> const IntegralValue* {
    const auto site = ImportedScope(file, scope, use, name);
    if (!site.first) {
      return nullptr;
    }
    const auto& values = Values(site.first, site.second, {});
    const auto value = values.find(name);
    return value == values.end() ? nullptr : &value->second;
  }

  auto ImportedType(const SL::FileContent* file, SL::NodeId use,
                    std::string_view name) -> Site {
    for (auto scope = LexicalScope(file, use); scope;
         scope = LexicalScope(file, scope)) {
      if (BindingsAt(file, scope, use).contains(name) ||
          EnumMayHide(file, scope, name, use)) {
        return {};
      }
      if (HasImport(file, scope, use, name)) {
        const auto imported = ImportedScope(file, scope, use, name);
        if (!imported.first) {
          return {};
        }
        const auto& bindings = InScope(imported.first, imported.second);
        const auto declaration = bindings.find(name);
        return declaration != bindings.end() && declaration->second &&
                       IsTypeDeclaration(imported.first, declaration->second)
                   ? Site{imported.first, declaration->second}
                   : Site{};
      }
    }
    return {};
  }

  auto HasImport(const SL::FileContent* file, SL::NodeId scope, SL::NodeId use,
                 std::string_view name) -> bool {
    return std::ranges::any_of(
        file->sl_collect_all(scope, SL::VObjectType::paPackage_import_item),
        [&](auto import) {
          return LexicalScope(file, import) == scope &&
                 Precedes(file, import, use) &&
                 ImportMayBind(file, import, name);
        });
  }

  auto PackageIsVisible(const SL::FileContent* file, SL::NodeId use,
                        std::string_view name) -> bool {
    using enum SL::VObjectType;
    for (auto scope = LexicalScope(file, use); scope;
         scope = LexicalScope(file, scope)) {
      // The grammar can use class qualification for a package reference.
      // A visible declaration or import can change what the prefix denotes.
      const auto& declarations = BindingsAt(file, scope, use);
      if (const auto entry = declarations.find(name);
          entry != declarations.end() &&
          (!entry->second || IsTypeDeclaration(file, entry->second))) {
        return false;
      }
      for (const auto import :
           file->sl_collect_all(scope, paPackage_import_item)) {
        if (LexicalScope(file, import) == scope &&
            Precedes(file, import, use)) {
          if (ImportMayBind(file, import, name)) {
            return false;
          }
        }
      }
      if (file->Type(scope) == paPackage_declaration) {
        return true;  // Packages cannot see compilation-unit declarations.
      }
      if (file->Type(scope) == paModule_declaration ||
          file->Type(scope) == paSource_text) {
        return std::ranges::none_of(unitDeclarations_,
                                    [&](const Site& site) {
                                      return site.first->SymName(site.second) ==
                                                 name &&
                                             (site.first != file ||
                                              Precedes(file, site.second, use));
                                    }) &&
               std::ranges::none_of(
                   unitWildcardImports_, [&](const Site& site) {
                     return (site.first != file ||
                             Precedes(file, site.second, use)) &&
                            ImportMayBind(site.first, site.second, name);
                   });
      }
    }
    return false;
  }

  auto PackageLookupAt(const SL::FileContent* file, SL::NodeId use)
      -> PackageLookup {
    return [this, file, use](std::string_view name) -> const LocalValues* {
      const auto entry = packageSites_.find(name);
      if (entry == packageSites_.end() || !entry->second.first ||
          !PackageIsVisible(file, use, name)) {
        return nullptr;
      }
      return &Values(entry->second.first, entry->second.second, {});
    };
  }

  auto InScope(const SL::FileContent* file, SL::NodeId scope)
      -> const Bindings& {
    auto [entry, inserted] = bindings_.try_emplace({file, scope});
    if (inserted) {
      const auto bind = [&](SL::NodeId name, SL::NodeId declaration) {
        auto [binding, unique] =
            entry->second.try_emplace(file->SymName(name), declaration);
        if (!unique) {
          binding->second = {};
        }
      };
      for (const auto kind : kScopedDeclarations) {
        for (const auto declaration : file->sl_collect_all(scope, kind)) {
          const auto name = DeclarationName(file, declaration);
          if (name && LexicalScope(file, declaration) == scope) {
            bind(name, declaration);
          }
        }
      }
      const auto bindPort = [&](SL::NodeId name) {
        if (!name || LexicalScope(file, name) != scope) {
          return;
        }
        const auto found = entry->second.find(file->SymName(name));
        if (found != entry->second.end() && found->second &&
            file->Type(file->Parent(name)) !=
                SL::VObjectType::paAnsi_port_declaration &&
            (file->Type(found->second) ==
                 SL::VObjectType::paVariable_decl_assignment ||
             file->Type(found->second) ==
                 SL::VObjectType::paNet_decl_assignment)) {
          // A non-ANSI port and its completing variable/net declaration
          // describe the same object, not two ambiguous declarations.
          return;
        }
        bind(name, name);
      };
      for (const auto port : file->sl_collect_all(
               scope, SL::VObjectType::paAnsi_port_declaration)) {
        bindPort(AnsiPortName(file, port));
      }
      for (const auto kind :
           {SL::VObjectType::paList_of_port_identifiers,
            SL::VObjectType::paList_of_variable_port_identifiers}) {
        for (const auto list : file->sl_collect_all(scope, kind)) {
          for (auto name = file->Child(list); name;
               name = file->Sibling(name)) {
            if (IsPortName(file, name)) {
              bindPort(name);
            }
          }
        }
      }
      for (const auto list : file->sl_collect_all(
               scope, SL::VObjectType::paList_of_type_assignments)) {
        if (LexicalScope(file, list) != scope) {
          continue;
        }
        for (auto name = file->Child(list); name; name = file->Sibling(name)) {
          if (file->Type(name) == SL::VObjectType::slStringConst) {
            // Visit only declared names, never references inside default types.
            bind(name, name);
          }
        }
      }
    }
    return entry->second;
  }

  auto ConstantValue(const SL::FileContent* file, SL::NodeId declaration)
      -> const IntegralValue* {
    using enum SL::VObjectType;
    if (!declaration || file->Type(declaration) != paParam_assignment ||
        IsTypeDeclaration(file, declaration) ||
        !IsLocalParameter(file, declaration)) {
      return nullptr;
    }
    const Site site{file, declaration};
    if (const auto found = constants_.find(site); found != constants_.end()) {
      return &found->second;
    }
    if (!resolvingConstants_.insert(site).second) {
      return nullptr;
    }
    const auto owner = ParameterOwner(file, declaration);
    const auto typeNode = owner ? file->Child(owner) : SL::NodeId{};
    const auto expression = file->Sibling(file->Child(declaration));
    const auto type = ResolveType(file, typeNode);
    std::optional<IntegralValue> value;
    if (expression && (type || !typeNode || !file->Child(typeNode))) {
      // Dependencies are resolved at this declaration's initializer, never
      // against the environment of a later reference to the constant.
      const auto initializer =
          ParseIntegral(file, expression, ConstantsAt(file, expression),
                        PackageLookupAt(file, expression));
      if (initializer) {
        auto width = type ? type->width : 0;
        // An unsized initializer gives an implicit parameter at least 32 bits
        // (6.20.2). Keep its fill semantics until that width is established.
        // Unary/binary results have their own size, unlike a bare fill literal.
        if (width == 0 && initializer->fillsContext) {
          width = kMinimumUnsizedWidth;
        }
        value = EvaluateIntegral(*initializer, width);
      }
    }
    resolvingConstants_.erase(site);
    if (!value) {
      return nullptr;
    }
    if (type) {
      if (type->width != 0) {
        value->bits.resize(type->width,
                           value->isSigned ? value->bits.back() : '0');
      }
      value->isSigned = type->isSigned;
      value->rightBound = type->rightBound;
      value->ascending = type->ascending;
      value->multidimensional = type->dimensions > 1;
    }
    return &constants_.emplace(site, std::move(*value)).first->second;
  }

  auto Values(const SL::FileContent* file, SL::NodeId scope, SL::NodeId use)
      -> const LocalValues& {
    using enum SL::VObjectType;
    // Each expression has its own visible environment. Only proven constant
    // values are shared, keyed by declaration identity rather than spelling.
    const LookupPoint site{file, scope, use};
    auto& values = values_[site];
    if (!resolving_.insert(site).second) {
      return values;
    }
    const auto& bindings = BindingsAt(file, scope, use);
    const auto parent = LexicalScope(file, scope);
    if (parent) {
      for (const auto& [name, value] : Values(file, parent, use)) {
        if (!bindings.contains(name) && !HasImport(file, scope, use, name) &&
            !EnumMayHide(file, scope, name, use)) {
          values.try_emplace(name, value);
        }
      }
    }
    std::set<std::string_view> importedNames;
    for (const auto import :
         file->sl_collect_all(scope, paPackage_import_item)) {
      if (LexicalScope(file, import) != scope || !Precedes(file, import, use)) {
        continue;
      }
      if (const auto name = ImportedName(file, import)) {
        importedNames.insert(*name);
      } else {
        const auto package = file->Child(import);
        const auto entry = packageSites_.find(file->SymName(package));
        if (entry != packageSites_.end() && entry->second.first) {
          for (const auto& [name, declaration] :
               InScope(entry->second.first, entry->second.second)) {
            importedNames.insert(name);
          }
        }
      }
    }
    for (const auto name : importedNames) {
      if (!bindings.contains(name)) {
        if (const auto* value = ImportedValue(file, scope, use, name)) {
          values.try_emplace(name, *value);
        }
      }
    }
    for (const auto& [name, declaration] : bindings) {
      if (const auto* value = ConstantValue(file, declaration)) {
        values.try_emplace(name, *value);
      }
    }
    resolving_.erase(site);
    return values;
  }

  std::span<const SL::FileContent* const> files_;
  std::map<Site, size_t> order_;
  std::map<Site, Bindings> bindings_;
  std::map<LookupPoint, Bindings> visibleBindings_;
  std::map<Site, IntegralValue> constants_;
  std::set<Site> resolvingConstants_;
  std::map<LookupPoint, LocalValues> values_;
  LocalValues empty_;
  std::map<std::string_view, Site> packageSites_;
  std::set<LookupPoint> resolving_;
  std::vector<Site> unitDeclarations_;
  std::vector<Site> unitWildcardImports_;
};

auto FindLvalueDeclaration(const SL::FileContent* file, SL::NodeId assignment,
                           SL::NodeId rhs, size_t nested,
                           Declarations& declarations) -> PatternTarget {
  using enum SL::VObjectType;
  const auto lhs = file->Child(assignment);
  if (!lhs ||
      (file->Type(lhs) != paVariable_lvalue &&
       file->Type(lhs) != paNet_lvalue) ||
      file->Sibling(rhs)) {
    return {};
  }
  const bool netLvalue = file->Type(lhs) == paNet_lvalue;
  auto expression = file->Sibling(lhs);
  if (file->Type(assignment) == paOperator_assignment) {
    if (!expression || file->Type(expression) != paAssignOp_Assign) {
      return {};
    }
    expression = file->Sibling(expression);
  }
  if (expression != rhs) {
    return {};
  }
  const auto identifier = file->Child(lhs);
  const auto select = identifier ? file->Sibling(identifier) : SL::NodeId{};
  if (!identifier ||
      file->Type(identifier) != paPs_or_hierarchical_identifier || !select ||
      file->Type(select) != (netLvalue ? paConstant_select : paSelect) ||
      file->Sibling(select)) {
    return {};
  }
  const auto name = file->Child(identifier);
  const auto bits = file->Child(select);
  if (!name || file->Type(name) != slStringConst || file->Sibling(name) ||
      !bits ||
      file->Type(bits) != (netLvalue ? paConstant_bit_select : paBit_select) ||
      file->Sibling(bits)) {
    return {};
  }
  for (auto index = file->Child(bits); index; index = file->Sibling(index)) {
    if (file->Type(index) !=
        (netLvalue ? paConstant_expression : paExpression)) {
      return {};
    }
    ++nested;
  }
  const auto declaration = declarations.Find(file, lhs, file->SymName(name));
  return declaration &&
                 (file->Type(declaration) == paVariable_decl_assignment ||
                  file->Type(declaration) == paNet_decl_assignment ||
                  IsPortName(file, declaration))
             ? PatternTarget{declaration, nested, {}}
             : PatternTarget{};
}

auto FindArrayDeclaration(const SL::FileContent* file, SL::NodeId pattern,
                          const PatternContexts& contexts,
                          Declarations& declarations) -> PatternTarget {
  using enum SL::VObjectType;
  size_t nested = 0;
  SL::NodeId previous;
  for (auto node = pattern; node; previous = node, node = file->Parent(node)) {
    switch (file->Type(node)) {
      case paAssignment_pattern: {
        if (node != pattern) {
          ++nested;
        }
        const auto match = contexts.patterns.find(AstLocation(file, node));
        if (match == contexts.patterns.end() || match->second == nullptr) {
          break;
        }
        const auto binding = contexts.targets.find(match->second);
        if (binding == contexts.targets.end() || binding->second == nullptr) {
          break;
        }
        const auto& target = *binding->second;
        const auto module = EnclosingModule(file, node);
        const auto targetLocation = UhdmLocation(target);
        if (!module || !targetLocation) {
          return {};
        }
        SL::NodeId found;
        for (const auto kind :
             {paVariable_decl_assignment, paNet_decl_assignment}) {
          for (const auto declaration : file->sl_collect_all(module, kind)) {
            const auto name = file->Child(declaration);
            if (name && file->SymName(name) == target.VpiName() &&
                AstLocation(file, declaration) == *targetLocation) {
              if (found) {
                return {};
              }
              found = declaration;
            }
          }
        }
        // Surelog may bind a reference to a later shadowing declaration.
        // Accept its semantic target only when lexical lookup at the pattern
        // confirms the same declaration; otherwise use the AST lvalue path.
        if (found && declarations.Find(file, node, target.VpiName()) == found) {
          return {found, nested};
        }
        break;  // Ports may only be identifiable by their lexical AST binding.
      }
      case paVariable_decl_assignment:
      case paNet_decl_assignment:
        return {node, nested};
      case paAnsi_port_declaration:
        return {AnsiPortName(file, node), nested};
      case paConcatenation:
        if (TypedPatternBody(file, file->Parent(node)) != node) {
          return {};
        }
        if (node != pattern) {
          ++nested;
        }
        break;
      case paCast:
        if (TypedPatternBody(file, node) == previous) {
          return {{}, nested, file->Child(node)};
        }
        return {};
      case paOperator_assignment:
      case paNonblocking_assignment:
      case paNet_assignment:
      case paVariable_assignment:
        return FindLvalueDeclaration(file, node, previous, nested,
                                     declarations);
      case paAssignment_pattern_expression:
      case paConstant_assignment_pattern_expression:
      case paConstant_primary:
      case paConstant_expression:
      case paPrimary:
      case paExpression:
        if (file->Child(node) != previous || file->Sibling(previous)) {
          return {};
        }
        break;
      default:
        return {};
    }
  }
  return {};
}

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

// Distinguish an ambiguous type name from a definite value expression.
auto MayNameIndexType(const SL::FileContent* file, SL::NodeId node) -> bool {
  using enum SL::VObjectType;
  while (node) {
    const auto kind = file->Type(node);
    if (kind == slStringConst || kind == paPackage_scope ||
        kind == paClass_scope) {
      return true;
    }
    if (kind != paConstant_expression && kind != paConstant_primary &&
        kind != paPrimary_literal) {
      return false;
    }
    const auto child = file->Child(node);
    const auto next = child ? file->Sibling(child) : SL::NodeId{};
    if (next) {
      if (file->Type(child) == paPackage_scope ||
          file->Type(child) == paClass_scope) {
        return true;
      }
      const auto bit = file->Child(next);
      return file->Type(child) == slStringConst &&
             file->Type(next) == paConstant_select && bit &&
             file->Type(bit) == paConstant_bit_select && !file->Child(bit) &&
             !file->Sibling(bit) && !file->Sibling(next);
    }
    node = child;
  }
  return false;
}

auto DimensionIndex(const SL::FileContent* file, SL::NodeId dimension,
                    size_t& nested, Declarations& declarations)
    -> std::optional<IndexContext> {
  using enum SL::VObjectType;
  if (nested != 0) {
    --nested;
    return {};
  }
  const auto kind = file->Type(dimension) == paVariable_dimension
                        ? file->Child(dimension)
                        : dimension;
  const auto index = kind ? file->Child(kind) : SL::NodeId{};
  if (!kind || !index) {
    return UnknownIndex::UnresolvedDimension;
  }
  if (const auto type = declarations.ResolveType(file, index)) {
    return AssociativeArrayIndex{*type};
  }
  if (file->Type(kind) == paUnpacked_dimension) {
    const auto reference = ReadIndexTypeReference(file, index);
    const auto binding = reference.name.empty() || !reference.package.empty()
                             ? SL::NodeId{}
                             : declarations.Find(file, index, reference.name);
    if (file->Type(index) == paConstant_range ||
        !MayNameIndexType(file, index) ||
        (binding &&
         (file->Type(binding) == paParam_assignment ||
          file->Type(binding) == paEnum_name_declaration) &&
         !IsTypeDeclaration(file, binding)) ||
        declarations.IsConstantReference(file, index, reference)) {
      return FixedArrayIndex{};
    }
  }
  return UnknownIndex::UnresolvedDimension;
}

auto ArrayIndex(const SL::FileContent* file, const PatternTarget& target,
                Declarations& declarations) -> IndexContext {
  using enum SL::VObjectType;
  auto nested = target.nested;
  auto typeNode = target.explicitType;
  if (!typeNode) {
    const auto declaration = target.declaration;
    if (!declaration) {
      return UnknownIndex::UnboundTarget;
    }
    const auto name =
        IsPortName(file, declaration) ? declaration : file->Child(declaration);
    for (auto dimension = name ? file->Sibling(name) : SL::NodeId{};
         dimension && (file->Type(dimension) == paVariable_dimension ||
                       file->Type(dimension) == paUnpacked_dimension);
         dimension = file->Sibling(dimension)) {
      if (auto index = DimensionIndex(file, dimension, nested, declarations)) {
        return *index;
      }
    }
    if (IsPortName(file, declaration)) {
      typeNode = PortTypeNode(file, declaration);
    } else {
      const auto list = file->Parent(declaration);
      const auto owner = list ? file->Parent(list) : SL::NodeId{};
      typeNode = owner ? file->Child(owner) : SL::NodeId{};
      if (owner && file->Type(owner) == paNet_declaration) {
        // Net kind, strength and delay precede the actual element type.
        for (auto part = file->Child(owner); part; part = file->Sibling(part)) {
          if (file->Type(part) == paData_type_or_implicit) {
            typeNode = part;
            break;
          }
        }
      }
    }
  }
  const auto type = declarations.ResolveArrayType(file, typeNode);
  for (const auto& dimension : type.dimensions) {
    if (auto index = DimensionIndex(dimension.file, dimension.node, nested,
                                    declarations)) {
      return *index;
    }
  }
  if (type.integral && nested < type.integral->dimensions) {
    return FixedArrayIndex{};
  }
  return UnknownIndex::UnsupportedType;
}

auto EvaluatedKey(const SL::FileContent* file, SL::NodeId key,
                  const IndexContext& context, Declarations& declarations)
    -> std::optional<KeySignature> {
  if (std::holds_alternative<UnknownIndex>(context)) {
    return {};
  }
  const auto* associative = std::get_if<AssociativeArrayIndex>(&context);
  const auto width =
      associative ? std::optional{associative->type.width} : std::nullopt;
  if (auto value = declarations.Evaluate(file, key, width.value_or(0))) {
    return NumericSignature(std::move(*value), width);
  }
  return {};
}

void CheckPattern(const SL::FileContent* file, SL::NodeId pattern,
                  const PatternContexts& contexts, Declarations& declarations,
                  SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  const auto target =
      FindArrayDeclaration(file, pattern, contexts, declarations);
  const auto index = ArrayIndex(file, target, declarations);
  std::set<KeySignature> seenKeys;
  // Only direct keys belong here; each nested pattern is checked separately.
  for (auto label = file->Child(pattern); label; label = file->Sibling(label)) {
    const auto kind = file->Type(label);
    const auto key = file->Child(label);
    const bool typedLabel = kind == SL::VObjectType::paArray_member_label;
    if (kind != SL::VObjectType::paStructure_pattern_key &&
        kind != SL::VObjectType::paArray_pattern_key && !typedLabel) {
      continue;
    }
    if (!key && !typedLabel) {
      continue;
    }
    KeySignature signature;
    if (!key) {
      // Surelog represents a typed pattern's default label without a child.
      signature.emplace_back(SL::VObjectType::paArray_member_label, "default");
    } else if (auto evaluated = EvaluatedKey(file, key, index, declarations)) {
      signature = std::move(*evaluated);
    } else {
      AppendKeySignature(file, key, signature);
    }
    if (!seenKeys.insert(std::move(signature)).second) {
      ReportError(file, label, "",
                  verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY, errors,
                  symbols);
    }
  }
}

void CheckPatterns(const SL::FileContent* file, const PatternContexts& contexts,
                   Declarations& declarations, SL::ErrorContainer* errors,
                   SL::SymbolTable* symbols) {
  if (file == nullptr || errors == nullptr || symbols == nullptr ||
      !file->getRootNode()) {
    return;
  }
  for (const auto pattern : file->sl_collect_all(
           file->getRootNode(), SL::VObjectType::paAssignment_pattern)) {
    CheckPattern(file, pattern, contexts, declarations, errors, symbols);
  }
  for (const auto cast :
       file->sl_collect_all(file->getRootNode(), SL::VObjectType::paCast)) {
    if (const auto body = TypedPatternBody(file, cast)) {
      CheckPattern(file, body, contexts, declarations, errors, symbols);
    }
  }
}

}  // namespace

void CheckDuplicateAssignmentPatternKey(
    std::span<const SL::FileContent* const> sourceFiles,
    const vpiHandle& uhdmDesign, SL::ErrorContainer* errors,
    SL::SymbolTable* symbols) {
  if (sourceFiles.empty() || errors == nullptr || symbols == nullptr) {
    return;
  }
  PatternContexts contexts;
  if (uhdmDesign != nullptr) {
    contexts.listenDesigns({uhdmDesign});
  }
  Declarations declarations(sourceFiles);
  for (const auto* fileContent : sourceFiles) {
    CheckPatterns(fileContent, contexts, declarations, errors, symbols);
  }
}
