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
#include <filesystem>
#include <iomanip>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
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

struct AssignmentCase {
  std::string filename;
  std::vector<unsigned> expectedLines;
  bool waive = false;
  std::vector<unsigned> expectedColumns;
  AssignmentCheck check = CheckNonblockingAssignmentInFunction;
  verihogg_lint::LintIdEnum diagnostic =
      verihogg_lint::LINT_NONBLOCKING_ASSIGNMENT_IN_FUNCTION;
};

void PrintTo(const AssignmentCase& testCase, std::ostream* output) {
  std::ostringstream diagnostic;
  diagnostic << "LN" << std::setfill('0') << std::setw(4)
             << static_cast<unsigned>(testCase.diagnostic);
  *output << "AssignmentCase{fixture=" << std::quoted(testCase.filename)
          << ", diagnostic=" << diagnostic.str()
          << ", waiver=" << (testCase.waive ? "true" : "false") << '}';
}

auto AlwaysCase(const std::string& filename, std::vector<unsigned> lines,
                std::vector<unsigned> columns, bool waive = false)
    -> AssignmentCase {
  return {"AlwaysKind/" + filename,
          std::move(lines),
          waive,
          std::move(columns),
          CheckAlwaysAssignmentKind,
          verihogg_lint::LINT_ALWAYS_ASSIGNMENT_KIND};
}

auto SelfCase(const std::string& filename, std::vector<unsigned> lines,
              std::vector<unsigned> columns, bool waive = false)
    -> AssignmentCase {
  return {"SelfAssignment/" + filename,
          std::move(lines),
          waive,
          std::move(columns),
          CheckSelfAssignment,
          verihogg_lint::LINT_SELF_ASSIGNMENT};
}

auto DuplicateKeyCase(const std::string& filename, std::vector<unsigned> lines,
                      std::vector<unsigned> columns, bool waive = false)
    -> AssignmentCase {
  return {"DuplicateKeys/" + filename,
          std::move(lines),
          waive,
          std::move(columns),
          nullptr,
          verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY};
}

TEST(AssignmentCasePrinting, IncludesFixtureDiagnosticAndWaiver) {
  EXPECT_EQ(::testing::PrintToString(SelfCase("direct.sv", {4}, {5}, true)),
            "AssignmentCase{fixture=\"SelfAssignment/direct.sv\", "
            "diagnostic=LN0812, waiver=true}");
  EXPECT_EQ(::testing::PrintToString(DuplicateKeyCase("clean.sv", {}, {})),
            "AssignmentCase{fixture=\"DuplicateKeys/clean.sv\", "
            "diagnostic=LN0813, waiver=false}");
}

class AssignmentStatementsTest
    : public ::testing::TestWithParam<AssignmentCase> {};

TEST_P(AssignmentStatementsTest, ReportsEachViolationAtItsLocation) {
  const auto& testCase = GetParam();
  const std::filesystem::path inputPath =
      std::filesystem::path{VERIHOGG_TEST_ASSIGNMENT_ROOT} / testCase.filename;
  ASSERT_TRUE(std::filesystem::is_regular_file(inputPath));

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
  if (testCase.waive) {
    ASSERT_FALSE(testCase.expectedLines.empty());
    waiver = waivers.emplace(
        kErrorType, SL::Waiver::WaiverData(kErrorType, inputFilename,
                                           testCase.expectedLines.front(), ""));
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
            testCase.waive ? 0 : testCase.expectedLines.size());

  const auto& diagnostics = errors.getErrors();
  ASSERT_EQ(diagnostics.size(), testCase.expectedLines.size());
  std::vector<unsigned> actualLines;
  std::vector<std::pair<unsigned, unsigned>> actualPositions;
  for (const auto& diagnostic : diagnostics) {
    EXPECT_EQ(diagnostic.getType(), kErrorType);
    ASSERT_EQ(diagnostic.getLocations().size(), 1U);
    const auto& location = diagnostic.getLocations().front();
    actualLines.push_back(location.m_line);
    actualPositions.emplace_back(location.m_line, location.m_column);
    EXPECT_GT(location.m_column, 0U);
    EXPECT_EQ(std::filesystem::path{SL::FileSystem::getInstance()->toPath(
                  location.m_fileId)},
              inputPath);
  }
  std::ranges::sort(actualLines);
  EXPECT_EQ(actualLines, testCase.expectedLines);
  if (!testCase.expectedColumns.empty()) {
    ASSERT_EQ(testCase.expectedLines.size(), testCase.expectedColumns.size());
    std::vector<std::pair<unsigned, unsigned>> expectedPositions;
    expectedPositions.reserve(testCase.expectedLines.size());
    for (std::size_t index = 0; index < testCase.expectedLines.size();
         ++index) {
      expectedPositions.emplace_back(testCase.expectedLines.at(index),
                                     testCase.expectedColumns.at(index));
    }
    std::ranges::sort(actualPositions);
    std::ranges::sort(expectedPositions);
    EXPECT_EQ(actualPositions, expectedPositions);
  }
}

INSTANTIATE_TEST_SUITE_P(
    AssignmentStatements, AssignmentStatementsTest,
    ::testing::Values(
        AssignmentCase{"direct.sv", {5}, false, {5}},
        AssignmentCase{"same_line.sv", {4, 4}, false, {5, 17}},
        AssignmentCase{"blocking.sv", {}}, AssignmentCase{"nested.sv", {7, 11}},
        AssignmentCase{"comparison.sv", {}},
        AssignmentCase{"outside_functions.sv", {}},
        AssignmentCase{"multiple.sv", {5, 6, 7}},
        AssignmentCase{"scopes.sv", {4, 11, 18}},
        AssignmentCase{"extern_method.sv", {7}},
        AssignmentCase{"constructor.sv", {4}},
        AssignmentCase{"direct.sv", {5}, true},
        AlwaysCase("ff_bad.sv", {4}, {5}), AlwaysCase("comb_bad.sv", {4}, {5}),
        AlwaysCase("clean.sv", {}, {}), AlwaysCase("outside.sv", {}, {}),
        AlwaysCase("compound.sv", {4}, {5}),
        AlwaysCase("updates_ff.sv", {5, 6, 7, 8, 10, 11, 13, 14, 15, 16},
                   {5, 5, 5, 5, 7, 7, 10, 10, 10, 10}),
        AlwaysCase("updates_contexts.sv", {}, {}),
        AlwaysCase("updates_for.sv", {5, 7, 12}, {7, 9, 7}),
        AlwaysCase("expression_updates.sv",
                   {6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                    16, 17, 18, 19, 19, 20, 20, 21, 22, 23},
                   {11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
                    11, 11, 11, 11, 16, 5,  10, 11, 11, 10}),
        AlwaysCase("expression_contexts.sv", {22}, {15}),
        AlwaysCase("expression_for.sv", {5}, {13}),
        AlwaysCase("task_context.sv", {8}, {5}),
        AlwaysCase("nested.sv", {5, 8, 10, 17, 19, 19}, {7, 12, 11, 7, 5, 13}),
        AlwaysCase("ff_bad.sv", {4}, {5}, true),
        AlwaysCase("comb_bad.sv", {4}, {5}, true),
        SelfCase("direct.sv", {4, 5, 6}, {5, 5, 5}),
        SelfCase("constant_indices.sv",
                 {10, 11, 12, 13, 14, 15, 16, 17, 21, 22},
                 {5, 5, 5, 5, 5, 5, 5, 5, 7, 7}),
        SelfCase("constant_indices_clean.sv", {}, {}),
        SelfCase("subroutine_indices.sv",
                 {7, 8, 9, 10, 13, 15, 20, 21, 22, 26, 27, 28, 29, 34, 35, 36,
                  39},
                 {5, 5, 5, 5, 7, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5}),
        SelfCase("subroutine_indices_clean.sv", {}, {}),
        SelfCase("foreach_indices.sv", {7, 8, 9, 11, 13, 16, 20, 21, 24},
                 {7, 7, 7, 9, 7, 9, 26, 5, 20}),
        SelfCase("foreach_indices_clean.sv", {}, {}),
        SelfCase("context_indices.sv",
                 {7, 8, 12, 16, 20, 23, 29, 30, 31, 38, 39, 43, 50},
                 {9, 9, 17, 15, 5, 7, 16, 25, 14, 5, 5, 5, 11}),
        SelfCase("context_indices_clean.sv", {}, {}),
        SelfCase("continuous_assignments.sv",
                 {11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 23},
                 {10, 10, 10, 10, 10, 10, 10, 11, 11, 10, 10, 10, 10, 17}),
        SelfCase("continuous_assignments_clean.sv", {}, {}),
        SelfCase("selectors.sv", {6, 7, 8}, {5, 5, 5}),
        SelfCase("binary_literal_indices.sv",
                 {7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23},
                 {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 10, 10}),
        SelfCase("binary_literal_indices_clean.sv", {}, {}),
        SelfCase("variable_indices.sv", {7, 8, 16}, {5, 5, 7}),
        SelfCase("compound_references.sv", {5, 8}, {5, 5}),
        SelfCase("slices.sv", {7, 8, 9, 10, 11, 12, 13}, {5, 5, 5, 5, 5, 5, 5}),
        SelfCase("slices_clean.sv", {}, {}),
        SelfCase("port_indices_ansi.sv", {7, 8, 9, 10, 11, 12, 13, 17, 26, 27},
                 {5, 5, 5, 5, 5, 5, 5, 7, 5, 5}),
        SelfCase("port_indices_nonansi.sv", {9, 10, 11, 12, 13, 14, 18},
                 {5, 5, 5, 5, 5, 5, 7}),
        SelfCase("port_indices_clean.sv", {}, {}),
        SelfCase("for_indices.sv", {8, 10, 11, 12, 14, 15, 18, 19, 22},
                 {7, 7, 7, 7, 7, 7, 7, 7, 7}),
        SelfCase("for_shadowing.sv", {6, 9, 11, 14, 18, 20},
                 {7, 9, 7, 9, 5, 11}),
        SelfCase("for_indices_clean.sv", {}, {}),
        SelfCase("nested.sv", {5, 8, 10, 14, 14}, {7, 12, 11, 5, 12}),
        SelfCase("clean.sv", {}, {}), SelfCase("scopes.sv", {7}, {5}),
        SelfCase("delayed.sv", {}, {}), SelfCase("scopes.sv", {7}, {5}, true),
        DuplicateKeyCase("timing_controls.sv",
                         {9, 11, 13, 15, 17, 19, 21, 23, 25},
                         {20, 21, 32, 33, 43, 44, 20, 22, 25}),
        DuplicateKeyCase("timing_target_contexts.sv", {6, 8, 10, 12},
                         {31, 23, 36, 24}),
        DuplicateKeyCase("shared_constant_values.sv",
                         {16, 18, 19, 21, 27, 29, 32, 33},
                         {17, 17, 17, 20, 23, 23, 17, 34}),
        DuplicateKeyCase("declaration_order_values.sv", {8, 10, 16, 24},
                         {17, 17, 17, 19}),
        DuplicateKeyCase("declaration_order_types.sv", {10, 12, 18, 26, 33, 40},
                         {17, 17, 17, 22, 22, 22}),
        DuplicateKeyCase("declaration_order_imports.sv",
                         {22, 24, 26, 28, 44, 46, 48, 50},
                         {22, 21, 29, 28, 22, 21, 29, 28}),
        DuplicateKeyCase("declaration_order_headers.sv", {8, 10, 22, 24},
                         {17, 17, 17, 17}),
        DuplicateKeyCase("declaration_order_qualified.sv", {17, 19}, {17, 21}),
        DuplicateKeyCase("declaration_order_targets.sv", {7, 8, 14, 17},
                         {20, 22, 20, 22}),
        DuplicateKeyCase("inferred_unbased_values.sv",
                         {13, 14, 17, 18, 20, 22, 24, 26, 28, 30, 32},
                         {20, 21, 24, 22, 31, 31, 36, 31, 32, 31, 21}),
        DuplicateKeyCase("inferred_unbased_dependencies.sv",
                         {16, 18, 20, 22, 24, 26, 28, 30, 35, 37},
                         {20, 23, 22, 28, 22, 23, 24, 26, 33, 22}),
        DuplicateKeyCase("inferred_unbased_parameters.sv",
                         {16, 18, 20, 22, 24, 26, 28, 39, 41, 43},
                         {24, 46, 46, 51, 20, 24, 23, 22, 20, 31}),
        DuplicateKeyCase("struct_bad.sv", {5, 6, 8}, {5, 5, 5}),
        DuplicateKeyCase("array_bad.sv", {5, 6}, {5, 5}),
        DuplicateKeyCase("signed_literals.sv", {5}, {26}),
        DuplicateKeyCase("literal_encodings.sv", {5, 6, 9, 11, 13, 14, 15},
                         {32, 32, 41, 41, 39, 32, 32}),
        DuplicateKeyCase("arithmetic_edges.sv",
                         {4, 6, 7, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19},
                         {27, 30, 33, 33, 30, 38, 32, 32, 29, 29, 32, 31, 32}),
        DuplicateKeyCase("qualified_keys.sv", {9, 10}, {48, 56}),
        DuplicateKeyCase("type_parameter_shadow.sv", {}, {}),
        DuplicateKeyCase("type_parameter_ports.sv", {}, {}),
        DuplicateKeyCase("type_parameter_mixed_ports.sv", {}, {}),
        DuplicateKeyCase("type_parameter_interface_class.sv", {}, {}),
        DuplicateKeyCase("type_parameter_unit_interface_class.sv", {}, {}),
        DuplicateKeyCase("type_parameter_scope_isolation.sv", {65, 67},
                         {18, 21}),
        DuplicateKeyCase("type_parameter_ports_scopes.sv", {24, 36, 38, 49, 51},
                         {23, 18, 21, 18, 21}),
        DuplicateKeyCase("type_parameter_ports_control.sv",
                         {16, 18, 28, 30, 40, 42}, {18, 21, 18, 21, 18, 21}),
        DuplicateKeyCase("type_parameter_unit.sv", {}, {}),
        DuplicateKeyCase("type_parameter_unit_value.sv", {14, 16}, {16, 19}),
        DuplicateKeyCase("type_parameter_control.sv", {11, 13, 23, 24},
                         {18, 21, 18, 21}),
        DuplicateKeyCase("resolved_type_parameters.sv",
                         {6, 7, 9, 19, 20, 22, 31, 32, 34, 43, 44, 46, 55, 56,
                          58, 67, 68, 70, 82},
                         {28, 19, 18, 28, 19, 18, 28, 19, 18, 28, 19, 18, 28,
                          19, 18, 28, 19, 18, 30}),
        DuplicateKeyCase("overridable_type_indices.sv", {6, 15, 24, 33, 42},
                         {18, 18, 18, 18, 18}),
        DuplicateKeyCase("aggregate_targets.sv",
                         {13, 22, 24, 26, 27, 29, 30, 32, 39},
                         {32, 18, 22, 28, 28, 31, 37, 46, 29}),
        DuplicateKeyCase("typed_pattern_targets.sv", {10, 12, 13, 15, 17},
                         {21, 27, 24, 21, 26}),
        DuplicateKeyCase("atomic_pattern_targets.sv",
                         {13, 15, 16, 17, 18, 19, 20, 21, 22},
                         {24, 21, 22, 21, 26, 25, 27, 33, 27}),
        DuplicateKeyCase("implicit_constant_types.sv",
                         {14, 16, 18, 20, 22, 23, 25, 30},
                         {29, 29, 36, 38, 33, 28, 34, 29}),
        DuplicateKeyCase("independent_scope_constants.sv",
                         {14, 21, 33, 42, 46, 56, 66, 72},
                         {18, 18, 18, 18, 20, 18, 19, 18}),
        DuplicateKeyCase("cross_package_constants.sv", {20, 22, 24},
                         {32, 43, 34}),
        DuplicateKeyCase("package_namespace_precedence.sv", {18, 20}, {36, 18}),
        DuplicateKeyCase("imported_index_dependencies.sv", {19, 21, 23},
                         {28, 40, 29}),
        DuplicateKeyCase("compilation_unit_pattern_types.sv", {17, 19, 21},
                         {18, 28, 38}),
        DuplicateKeyCase("ansi_port_targets.sv",
                         {15, 17, 19, 20, 22, 23, 24, 25, 26, 27, 28, 34},
                         {18, 22, 17, 17, 18, 18, 31, 32, 31, 28, 26, 20}),
        DuplicateKeyCase("nonansi_port_targets.sv",
                         {10, 11, 13, 14, 16, 17, 26, 27},
                         {18, 18, 17, 17, 18, 18, 18, 17}),
        DuplicateKeyCase("port_index_types.sv",
                         {14, 16, 17, 18, 20, 22, 23, 30, 39},
                         {18, 18, 32, 32, 31, 26, 28, 28, 18}),
        DuplicateKeyCase("port_header_contexts.sv", {2, 9, 22, 32},
                         {37, 18, 20, 18}),
        DuplicateKeyCase("continuous_patterns.sv",
                         {6, 15, 17, 19, 21, 22, 23, 24, 26, 30},
                         {36, 42, 32, 32, 33, 36, 33, 33, 39, 37}),
        DuplicateKeyCase("continuous_port_patterns.sv",
                         {9, 11, 13, 14, 15, 23, 25},
                         {22, 33, 34, 28, 32, 22, 22}),
        DuplicateKeyCase("continuous_index_types.sv",
                         {17, 19, 21, 23, 25, 27, 29},
                         {28, 48, 41, 40, 40, 33, 33}),
        DuplicateKeyCase("explicit_import_values.sv",
                         {12, 14, 18, 28, 37, 47, 57, 65},
                         {18, 22, 20, 18, 18, 18, 18, 18}),
        DuplicateKeyCase("explicit_import_types.sv",
                         {15, 17, 23, 32, 42, 58, 67, 76, 84},
                         {18, 18, 20, 18, 18, 28, 28, 28, 18}),
        DuplicateKeyCase("explicit_import_dependencies.sv", {23, 25, 36, 38},
                         {42, 42, 18, 18}),
        DuplicateKeyCase("explicit_import_unit.sv", {17, 23, 27}, {23, 18, 20}),
        DuplicateKeyCase("index_types.sv", {5, 7}, {25, 22}),
        DuplicateKeyCase("typedef_index_types.sv", {18, 19, 21, 23, 25},
                         {24, 23, 22, 31, 32}),
        DuplicateKeyCase("unbased_literals.sv", {6, 7, 9, 12, 13, 17},
                         {30, 29, 25, 27, 35, 34}),
        DuplicateKeyCase("scoped_index_types.sv", {10, 11, 12, 20, 22},
                         {29, 30, 32, 24, 23}),
        DuplicateKeyCase("scoped_constants.sv", {8, 10, 11, 16, 18},
                         {26, 34, 34, 25, 30}),
        DuplicateKeyCase("pattern_contexts.sv", {3, 7, 8}, {32, 27, 28}),
        DuplicateKeyCase(
            "resolved_index_contexts.sv",
            {18, 20, 22, 24, 26, 28, 31, 32, 40, 47, 49, 51, 53, 77},
            {32, 23, 34, 26, 26, 38, 37, 39, 23, 29, 29, 31, 27, 50}),
        DuplicateKeyCase("numeric_values.sv",
                         {9, 10, 11, 12, 13, 14, 15, 17, 19, 20, 21, 22},
                         {34, 23, 30, 27, 25, 26, 32, 26, 26, 29, 27, 26}),
        DuplicateKeyCase("constant_values.sv", {7, 8}, {27, 27}),
        DuplicateKeyCase("constant_dependencies.sv", {8}, {30}),
        DuplicateKeyCase("instance_overrides.sv", {}, {}),
        DuplicateKeyCase("clean.sv", {}, {}),
        DuplicateKeyCase("nested_clean.sv", {}, {}),
        DuplicateKeyCase("nested.sv", {5, 6}, {25, 5}),
        DuplicateKeyCase("special_keys.sv", {4, 5}, {23, 28}),
        DuplicateKeyCase("named_keys.sv", {7, 8, 9}, {29, 26, 33}),
        DuplicateKeyCase("waiver.sv", {3}, {27}),
        DuplicateKeyCase("waiver.sv", {3}, {27}, true)),
    [](const ::testing::TestParamInfo<AssignmentCase>& testInfo) {
      return (testInfo.param.diagnostic ==
                      verihogg_lint::LINT_DUPLICATE_ASSIGNMENT_PATTERN_KEY
                  ? "keys_"
              : testInfo.param.check == CheckSelfAssignment       ? "self_"
              : testInfo.param.check == CheckAlwaysAssignmentKind ? "always_"
                                                                  : "") +
             std::filesystem::path{testInfo.param.filename}.stem().string() +
             (testInfo.param.waive ? "_waived" : "");
    });

}  // namespace
