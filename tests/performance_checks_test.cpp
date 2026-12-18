#include <Surelog/API/Surelog.h>
#include <Surelog/CommandLine/CommandLineParser.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/ErrorReporting/ErrorDefinition.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <gtest/gtest.h>

#include <array>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "main/lint_rules.h"
#include "rules/long_if_else_if.h"
#include "rules/process_not_sensitive_to_signal.h"
#include "rules/single_element_concatenation.h"
#include "rules/wildcard_index_forbidden.h"
#include "utils/init.h"

namespace fs = std::filesystem;
namespace SL = SURELOG;

auto basePathPerformance() -> fs::path {
#ifdef VERIHOGG_TEST_PERFORMANCE_ROOT
  return fs::path(VERIHOGG_TEST_PERFORMANCE_ROOT);
#else
  return fs::current_path() / ".." / ".." / "tests" / "PerformanceChecks";
#endif
}

auto compilePerformanceFile(const fs::path& path, SL::SymbolTable* symbols,
                            SL::ErrorContainer* errors)
    -> std::pair<SL::Design*, SL::FileContent*> {
  auto clp =
      std::make_unique<SL::CommandLineParser>(errors, symbols, false, false);
  InitCommandLineParser(clp.get());
  std::string path_str = path.string();
  std::array<const char*, 2> argv = {"", path_str.c_str()};
  if (!clp->parseCommandLine(2, argv.data())) {
    return {nullptr, nullptr};
  }
  auto compiler = start_compiler(clp.get());
  auto design = get_design(compiler);
  if (!design) {
    return {nullptr, nullptr};
  }
  auto fcs = design->getAllFileContents();
  SL::FileContent* fc = fcs.empty() ? nullptr : fcs.begin()->second;
  return {design, fc};
}

void expectNoErrorsPerformance(
    const fs::path& dir,
    const std::function<void(const SL::FileContent*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check) {
  for (auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    std::cout << "TESTING FILE: " << entry.path() << "\n";
    auto symbols = std::make_unique<SL::SymbolTable>();
    auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
    auto [design, fc] =
        compilePerformanceFile(entry.path(), symbols.get(), errors.get());
    ASSERT_NE(design, nullptr);
    ASSERT_NE(fc, nullptr);
    check(fc, errors.get(), symbols.get());
    errors->printMessages();
    EXPECT_EQ(errors->getErrors().size(), 0);
  }
}

void expectErrorPerformance(
    const fs::path& dir, verihogg_lint::LintIdEnum expected,
    const std::function<void(const SL::FileContent*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check) {
  for (auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    std::cout << "TESTING FILE: " << entry.path() << "\n";
    auto symbols = std::make_unique<SL::SymbolTable>();
    auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
    auto [design, fc] =
        compilePerformanceFile(entry.path(), symbols.get(), errors.get());
    ASSERT_NE(design, nullptr);
    ASSERT_NE(fc, nullptr);
    check(fc, errors.get(), symbols.get());
    errors->printMessages();
    bool found = false;
    for (auto& err : errors->getErrors()) {
      if (static_cast<int>(err.getType()) == static_cast<int>(expected)) {
        found = true;
        break;
      }
    }
    EXPECT_TRUE(found);
  }
}

TEST(WildcardIndexForbiddenTest, NoError) {
  expectNoErrorsPerformance(basePathPerformance() / "WildcardIndex" / "NoError",
                            CheckWildcardIndexForbidden);
}

TEST(WildcardIndexForbiddenTest, RaiseError) {
  expectErrorPerformance(basePathPerformance() / "WildcardIndex" / "RaiseError",
                         verihogg_lint::LINT_WILDCARD_INDEX_FORBIDDEN,
                         CheckWildcardIndexForbidden);
}

TEST(LongIfElseIfTest, NoError) {
  expectNoErrorsPerformance(basePathPerformance() / "LongIfElseIf" / "NoError",
                            CheckLongIfElseIf);
}

TEST(LongIfElseIfTest, RaiseError) {
  expectErrorPerformance(basePathPerformance() / "LongIfElseIf" / "RaiseError",
                         verihogg_lint::LINT_LONG_IF_ELSE_IF,
                         CheckLongIfElseIf);
}

TEST(ProcessNotSensitiveToSignalTest, NoError) {
  expectNoErrorsPerformance(
      basePathPerformance() / "ProcessNotSensitiveToSignal" / "NoError",
      CheckProcessNotSensitiveToSignal);
}

TEST(ProcessNotSensitiveToSignalTest, RaiseError) {
  expectErrorPerformance(
      basePathPerformance() / "ProcessNotSensitiveToSignal" / "RaiseError",
      verihogg_lint::LINT_PROCESS_NOT_SENSITIVE_TO_SIGNAL,
      CheckProcessNotSensitiveToSignal);
}

TEST(SingleElementConcatenationTest, NoError) {
  expectNoErrorsPerformance(
      basePathPerformance() / "SingleElementConcatenation" / "NoError",
      CheckSingleElementConcatenation);
}

TEST(SingleElementConcatenationTest, RaiseError) {
  expectErrorPerformance(
      basePathPerformance() / "SingleElementConcatenation" / "RaiseError",
      verihogg_lint::LINT_SINGLE_ELEMENT_CONCATENATION,
      CheckSingleElementConcatenation);
}

auto main(int argc, char** argv) -> int {
  ::testing::InitGoogleTest(&argc, argv);
  verihogg_lint::RegisterLintRules();
  return RUN_ALL_TESTS();
}
