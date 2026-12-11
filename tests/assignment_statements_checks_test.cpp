#include <Surelog/API/Surelog.h>
#include <Surelog/CommandLine/CommandLineParser.h>
#include <Surelog/Common/FileSystem.h>
#include <Surelog/Design/Design.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/ErrorReporting/Waiver.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "main/lint_rules.h"
#include "rules/always_assignment_kind.h"
#include "rules/duplicate_assignment_pattern_key.h"
#include "rules/nonblocking_assignment_in_function.h"
#include "rules/self_assignment.h"
#include "utils/init.h"

namespace SL = SURELOG;

namespace {

using AssignmentCheck = void (*)(const SL::FileContent*, SL::ErrorContainer*,
                                 SL::SymbolTable*);

enum class Waiver : std::uint8_t { Off, On };

struct AssignmentCase {
  std::string filename;
  AssignmentCheck check;
  verihogg_lint::LintIdEnum diagnostic;
  Waiver waiver;
};

using SourcePosition = std::pair<unsigned, unsigned>;
constexpr unsigned kAnyColumn = 0;

void PrintTo(const AssignmentCase& testCase, std::ostream* output) {
  std::ostringstream diagnostic;
  diagnostic << "LN" << std::setfill('0') << std::setw(4)
             << static_cast<unsigned>(testCase.diagnostic);
  *output << "AssignmentCase{fixture=" << std::quoted(testCase.filename)
          << ", diagnostic=" << diagnostic.str()
          << ", waiver=" << (testCase.waiver == Waiver::On ? "true" : "false")
          << '}';
}

auto FunctionCase(std::string filename, Waiver waiver = Waiver::Off)
    -> AssignmentCase {
  return {std::move(filename), CheckNonblockingAssignmentInFunction,
          verihogg_lint::LINT_NONBLOCKING_ASSIGNMENT_IN_FUNCTION, waiver};
}

auto AlwaysCase(const std::string& filename, Waiver waiver = Waiver::Off)
    -> AssignmentCase {
  return {"AlwaysKind/" + filename, CheckAlwaysAssignmentKind,
          verihogg_lint::LINT_ALWAYS_ASSIGNMENT_KIND, waiver};
}

auto SelfCase(const std::string& filename, Waiver waiver = Waiver::Off)
    -> AssignmentCase {
  return {"SelfAssignment/" + filename, CheckSelfAssignment,
          verihogg_lint::LINT_SELF_ASSIGNMENT, waiver};
}

auto DuplicateKeyCase(const std::string& filename, Waiver waiver = Waiver::Off)
    -> AssignmentCase {
  return {"DuplicateKeys/" + filename, nullptr,
          verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY, waiver};
}

// A trailing "// expect-error" marks one diagnostic anywhere on that line.
// " at columns 5, 17" checks exact positions, including multiple diagnostics
// on the same line. A colon can introduce a short explanation.
void ReadExpectedDiagnostics(const std::filesystem::path& path,
                             std::vector<SourcePosition>& positions) {
  std::ifstream fixture(path);
  ASSERT_TRUE(fixture.is_open()) << path;
  constexpr std::string_view kMarker = "// expect-error";
  constexpr std::string_view kColumns = " at columns ";
  constexpr std::string_view kSeparator = ", ";
  unsigned lineNumber = 0;
  for (std::string line; std::getline(fixture, line);) {
    ++lineNumber;
    const auto marker = line.find(kMarker);
    if (marker == std::string::npos) {
      continue;
    }
    SCOPED_TRACE(path.string() + ":" + std::to_string(lineNumber));
    std::string_view columns =
        std::string_view(line).substr(marker + kMarker.size());
    if (columns.ends_with('\r')) {
      columns.remove_suffix(1);
    }
    columns = columns.substr(0, columns.find(':'));
    if (columns.empty()) {
      positions.emplace_back(lineNumber, kAnyColumn);
      continue;
    }
    ASSERT_TRUE(columns.starts_with(kColumns)) << line;
    columns.remove_prefix(kColumns.size());
    while (true) {
      const auto separator = columns.find(kSeparator);
      const auto field = columns.substr(0, separator);
      unsigned column = 0;
      const auto* first = std::to_address(field.begin());
      const auto* last = std::to_address(field.end());
      const auto result = std::from_chars(first, last, column);
      ASSERT_TRUE(result.ec == std::errc{} && result.ptr == last &&
                  column > 0 && column <= marker)
          << line;
      positions.emplace_back(lineNumber, column);
      if (separator == std::string_view::npos) {
        break;
      }
      columns.remove_prefix(separator + kSeparator.size());
    }
  }
  ASSERT_FALSE(fixture.bad()) << path;
}

TEST(AssignmentCasePrinting, IncludesFixtureDiagnosticAndWaiver) {
  EXPECT_EQ(::testing::PrintToString(SelfCase("direct.sv", Waiver::On)),
            "AssignmentCase{fixture=\"SelfAssignment/direct.sv\", "
            "diagnostic=LN0812, waiver=true}");
  EXPECT_EQ(::testing::PrintToString(DuplicateKeyCase("clean.sv")),
            "AssignmentCase{fixture=\"DuplicateKeys/clean.sv\", "
            "diagnostic=LN0813, waiver=false}");
}

class AssignmentStatementsTest
    : public ::testing::TestWithParam<AssignmentCase> {};

TEST_P(AssignmentStatementsTest, ReportsEachViolationAtItsLocation) {
  const auto& testCase = GetParam();
  const std::filesystem::path inputPath =
      std::filesystem::path{VERIHOGG_TEST_ASSIGNMENT_ROOT} / testCase.filename;
  std::vector<SourcePosition> expectedPositions;
  ASSERT_NO_FATAL_FAILURE(
      ReadExpectedDiagnostics(inputPath, expectedPositions));
  std::ranges::sort(expectedPositions);

  SL::SymbolTable symbols;
  SL::ErrorContainer errors(&symbols);
  verihogg_lint::RegisterLintRules();
  SL::CommandLineParser commandLine(&errors, &symbols, false, false);
  InitCommandLineParser(&commandLine);

  const std::string inputFilename = inputPath.string();
  std::array<const char*, 3> arguments = {"verihogg-assignment-test",
                                          inputFilename.c_str(), "-nobuiltin"};
  ASSERT_TRUE(commandLine.parseCommandLine(static_cast<int>(arguments.size()),
                                           arguments.data()));

  const std::unique_ptr<SL::scompiler, decltype(&SL::shutdown_compiler)>
      compiler(SL::start_compiler(&commandLine), SL::shutdown_compiler);
  ASSERT_NE(compiler, nullptr);
  auto* design = SL::get_design(compiler.get());
  ASSERT_NE(design, nullptr);
  ASSERT_FALSE(design->getAllFileContents().empty());
  ASSERT_TRUE(errors.getErrors().empty())
      << "The fixture must parse and compile without Surelog errors";

  auto& waivers = SL::Waiver::getWaivers();
  auto waiver = waivers.end();
  const SL::ErrorDefinition::ErrorType kErrorType =
      verihogg_lint::LintId{testCase.diagnostic};
  const bool applyWaiver = testCase.waiver == Waiver::On;
  if (applyWaiver) {
    ASSERT_FALSE(expectedPositions.empty());
    waiver = waivers.emplace(
        kErrorType,
        SL::Waiver::WaiverData(kErrorType, inputFilename,
                               expectedPositions.front().first, ""));
  }
  if (testCase.diagnostic ==
      verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY) {
    std::vector<const SL::FileContent*> sourceFiles;
    sourceFiles.reserve(design->getAllFileContents().size());
    for (const auto& [fileId, fileContent] : design->getAllFileContents()) {
      sourceFiles.push_back(fileContent);
    }
    CheckDuplicateAssignmentPatternKey(sourceFiles, &errors, &symbols);
  } else {
    for (const auto& [fileId, fileContent] : design->getAllFileContents()) {
      testCase.check(fileContent, &errors, &symbols);
    }
  }
  if (waiver != waivers.end()) {
    waivers.erase(waiver);
  }

  EXPECT_EQ(errors.getErrorStats().nbError,
            applyWaiver ? 0 : expectedPositions.size());

  const auto& diagnostics = errors.getErrors();
  ASSERT_EQ(diagnostics.size(), expectedPositions.size());
  std::vector<SourcePosition> actualPositions;
  for (const auto& diagnostic : diagnostics) {
    EXPECT_EQ(diagnostic.getType(), kErrorType);
    ASSERT_EQ(diagnostic.getLocations().size(), 1U);
    const auto& location = diagnostic.getLocations().front();
    actualPositions.emplace_back(location.m_line, location.m_column);
    EXPECT_GT(location.m_column, 0U);
    EXPECT_EQ(std::filesystem::path{SL::FileSystem::getInstance()->toPath(
                  location.m_fileId)},
              inputPath);
  }
  std::ranges::sort(actualPositions);
  for (std::size_t index = 0; index < expectedPositions.size(); ++index) {
    const auto [expectedLine, expectedColumn] = expectedPositions.at(index);
    const auto [actualLine, actualColumn] = actualPositions.at(index);
    SCOPED_TRACE("Expected diagnostic at " + inputFilename + ":" +
                 std::to_string(expectedLine));
    EXPECT_EQ(actualLine, expectedLine);
    if (expectedColumn != kAnyColumn) {
      EXPECT_EQ(actualColumn, expectedColumn);
    }
  }
}

INSTANTIATE_TEST_SUITE_P(
    AssignmentStatements, AssignmentStatementsTest,
    ::testing::Values(
        FunctionCase("direct.sv"), FunctionCase("same_line.sv"),
        FunctionCase("blocking.sv"), FunctionCase("nested.sv"),
        FunctionCase("comparison.sv"), FunctionCase("outside_functions.sv"),
        FunctionCase("multiple.sv"), FunctionCase("scopes.sv"),
        FunctionCase("extern_method.sv"), FunctionCase("constructor.sv"),
        FunctionCase("direct.sv", Waiver::On), AlwaysCase("ff_bad.sv"),
        AlwaysCase("comb_bad.sv"), AlwaysCase("clean.sv"),
        AlwaysCase("outside.sv"), AlwaysCase("compound.sv"),
        AlwaysCase("updates_ff.sv"), AlwaysCase("updates_contexts.sv"),
        AlwaysCase("updates_for.sv"), AlwaysCase("expression_updates.sv"),
        AlwaysCase("expression_contexts.sv"), AlwaysCase("expression_for.sv"),
        AlwaysCase("task_context.sv"), AlwaysCase("nested.sv"),
        AlwaysCase("ff_bad.sv", Waiver::On),
        AlwaysCase("comb_bad.sv", Waiver::On), SelfCase("direct.sv"),
        SelfCase("constant_indices.sv"), SelfCase("constant_indices_clean.sv"),
        SelfCase("subroutine_indices.sv"),
        SelfCase("subroutine_indices_clean.sv"), SelfCase("foreach_indices.sv"),
        SelfCase("foreach_indices_clean.sv"), SelfCase("context_indices.sv"),
        SelfCase("context_indices_clean.sv"),
        SelfCase("continuous_assignments.sv"),
        SelfCase("continuous_assignments_clean.sv"), SelfCase("selectors.sv"),
        SelfCase("binary_literal_indices.sv"),
        SelfCase("binary_literal_indices_clean.sv"),
        SelfCase("variable_indices.sv"), SelfCase("compound_references.sv"),
        SelfCase("slices.sv"), SelfCase("slices_clean.sv"),
        SelfCase("port_indices_ansi.sv"), SelfCase("port_indices_nonansi.sv"),
        SelfCase("port_indices_clean.sv"), SelfCase("for_indices.sv"),
        SelfCase("for_shadowing.sv"), SelfCase("for_indices_clean.sv"),
        SelfCase("nested.sv"), SelfCase("clean.sv"), SelfCase("scopes.sv"),
        SelfCase("delayed.sv"), SelfCase("scopes.sv", Waiver::On),
        DuplicateKeyCase("timing_controls.sv"),
        DuplicateKeyCase("timing_target_contexts.sv"),
        DuplicateKeyCase("shared_constant_values.sv"),
        DuplicateKeyCase("declaration_order_values.sv"),
        DuplicateKeyCase("declaration_order_types.sv"),
        DuplicateKeyCase("declaration_order_imports.sv"),
        DuplicateKeyCase("declaration_order_headers.sv"),
        DuplicateKeyCase("declaration_order_qualified.sv"),
        DuplicateKeyCase("declaration_order_targets.sv"),
        DuplicateKeyCase("inferred_unbased_values.sv"),
        DuplicateKeyCase("inferred_unbased_dependencies.sv"),
        DuplicateKeyCase("inferred_unbased_parameters.sv"),
        DuplicateKeyCase("struct_bad.sv"), DuplicateKeyCase("array_bad.sv"),
        DuplicateKeyCase("signed_literals.sv"),
        DuplicateKeyCase("literal_encodings.sv"),
        DuplicateKeyCase("arithmetic_edges.sv"),
        DuplicateKeyCase("qualified_keys.sv"),
        DuplicateKeyCase("type_parameter_shadow.sv"),
        DuplicateKeyCase("type_parameter_ports.sv"),
        DuplicateKeyCase("type_parameter_mixed_ports.sv"),
        DuplicateKeyCase("type_parameter_interface_class.sv"),
        DuplicateKeyCase("type_parameter_unit_interface_class.sv"),
        DuplicateKeyCase("type_parameter_scope_isolation.sv"),
        DuplicateKeyCase("type_parameter_ports_scopes.sv"),
        DuplicateKeyCase("type_parameter_ports_control.sv"),
        DuplicateKeyCase("type_parameter_unit.sv"),
        DuplicateKeyCase("type_parameter_unit_value.sv"),
        DuplicateKeyCase("type_parameter_control.sv"),
        DuplicateKeyCase("resolved_type_parameters.sv"),
        DuplicateKeyCase("overridable_type_indices.sv"),
        DuplicateKeyCase("aggregate_targets.sv"),
        DuplicateKeyCase("typed_pattern_targets.sv"),
        DuplicateKeyCase("atomic_pattern_targets.sv"),
        DuplicateKeyCase("implicit_constant_types.sv"),
        DuplicateKeyCase("independent_scope_constants.sv"),
        DuplicateKeyCase("cross_package_constants.sv"),
        DuplicateKeyCase("package_namespace_precedence.sv"),
        DuplicateKeyCase("imported_index_dependencies.sv"),
        DuplicateKeyCase("compilation_unit_pattern_types.sv"),
        DuplicateKeyCase("ansi_port_targets.sv"),
        DuplicateKeyCase("nonansi_port_targets.sv"),
        DuplicateKeyCase("port_index_types.sv"),
        DuplicateKeyCase("port_header_contexts.sv"),
        DuplicateKeyCase("continuous_patterns.sv"),
        DuplicateKeyCase("continuous_port_patterns.sv"),
        DuplicateKeyCase("continuous_index_types.sv"),
        DuplicateKeyCase("explicit_import_values.sv"),
        DuplicateKeyCase("explicit_import_types.sv"),
        DuplicateKeyCase("explicit_import_dependencies.sv"),
        DuplicateKeyCase("explicit_import_unit.sv"),
        DuplicateKeyCase("index_types.sv"),
        DuplicateKeyCase("typedef_index_types.sv"),
        DuplicateKeyCase("unbased_literals.sv"),
        DuplicateKeyCase("scoped_index_types.sv"),
        DuplicateKeyCase("scoped_constants.sv"),
        DuplicateKeyCase("pattern_contexts.sv"),
        DuplicateKeyCase("resolved_index_contexts.sv"),
        DuplicateKeyCase("numeric_values.sv"),
        DuplicateKeyCase("constant_values.sv"),
        DuplicateKeyCase("constant_dependencies.sv"),
        DuplicateKeyCase("instance_overrides.sv"), DuplicateKeyCase("clean.sv"),
        DuplicateKeyCase("nested_clean.sv"), DuplicateKeyCase("nested.sv"),
        DuplicateKeyCase("special_keys.sv"), DuplicateKeyCase("named_keys.sv"),
        DuplicateKeyCase("waiver.sv"),
        DuplicateKeyCase("waiver.sv", Waiver::On)),
    [](const ::testing::TestParamInfo<AssignmentCase>& testInfo) {
      return (testInfo.param.diagnostic ==
                      verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY
                  ? "keys_"
              : testInfo.param.check == CheckSelfAssignment       ? "self_"
              : testInfo.param.check == CheckAlwaysAssignmentKind ? "always_"
                                                                  : "") +
             std::filesystem::path{testInfo.param.filename}.stem().string() +
             (testInfo.param.waiver == Waiver::On ? "_waived" : "");
    });

}  // namespace
