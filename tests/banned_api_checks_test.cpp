#include <Surelog/API/Surelog.h>
#include <Surelog/CommandLine/CommandLineParser.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/ErrorReporting/ErrorDefinition.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "main/lint_rules.h"
#include "rules/banned_display_write_tasks.h"
#include "rules/banned_program_blocks.h"
#include "rules/banned_psprintf.h"
#include "rules/banned_randsequence.h"
#include "rules/banned_simulation_control_tasks.h"
#include "rules/banned_void.h"
#include "utils/init.h"

namespace fs = std::filesystem;
namespace SL = SURELOG;

auto basePath() -> fs::path {
  return fs::current_path() / ".." / ".." / "tests" / "BannedApiChecks";
}

auto compileFile(const fs::path& path, SL::SymbolTable* symbols,
                 SL::ErrorContainer* errors,
                 const std::vector<std::string>& extra = {})
    -> std::pair<SL::Design*, SL::FileContent*> {
  auto clp =
      std::make_unique<SL::CommandLineParser>(errors, symbols, false, false);
  InitCommandLineParser(clp.get());
  std::vector<std::string> args;
  args.emplace_back("");
  args.push_back(path.string());
  for (const auto& arg : extra) {
    args.push_back(arg);
  }
  std::vector<const char*> argv;
  argv.reserve(args.size());
  for (const auto& arg : args) {
    argv.push_back(arg.c_str());
  }
  if (!clp->parseCommandLine(static_cast<int>(argv.size()), argv.data())) {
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

void expectNoErrors(
    const fs::path& dir,
    const std::function<void(SL::FileContent*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check) {
  for (auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    auto symbols = std::make_unique<SL::SymbolTable>();
    auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
    auto [design, fc] = compileFile(entry.path(), symbols.get(), errors.get());
    ASSERT_NE(design, nullptr);
    check(fc, errors.get(), symbols.get());
    errors->printMessages();
    EXPECT_EQ(errors->getErrors().size(), 0) << entry.path();
  }
}

void expectError(const fs::path& dir, verihogg_lint::LintIdEnum expected,
                 const std::function<void(SL::FileContent*, SL::ErrorContainer*,
                                          SL::SymbolTable*)>& check,
                 const std::vector<std::string>& extra = {}) {
  for (auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    auto symbols = std::make_unique<SL::SymbolTable>();
    auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
    auto [design, fc] =
        compileFile(entry.path(), symbols.get(), errors.get(), extra);
    ASSERT_NE(design, nullptr);
    check(fc, errors.get(), symbols.get());
    errors->printMessages();
    bool found = false;
    for (auto& err : errors->getErrors()) {
      if (static_cast<int>(err.getType()) == static_cast<int>(expected)) {
        found = true;
        break;
      }
    }
    EXPECT_TRUE(found) << entry.path();
  }
}

TEST(BannedProgramBlocks, NoError) {
  expectNoErrors(basePath() / "BannedProgramBlocks" / "NoError",
                 CheckBannedProgramBlocks);
}

TEST(BannedProgramBlocks, RaiseError) {
  expectError(basePath() / "BannedProgramBlocks" / "RaiseError",
              verihogg_lint::LINT_BANNED_PROGRAM_BLOCKS,
              CheckBannedProgramBlocks);
}

TEST(BannedRandsequence, NoError) {
  expectNoErrors(basePath() / "BannedRandsequence" / "NoError",
                 CheckBannedRandsequence);
}

TEST(BannedRandsequence, RaiseError) {
  expectError(basePath() / "BannedRandsequence" / "RaiseError",
              verihogg_lint::LINT_BANNED_RANDSEQUENCE, CheckBannedRandsequence);
}

TEST(BannedSimulationControlTasks, NoError) {
  expectNoErrors(basePath() / "BannedSimulationControlTasks" / "NoError",
                 CheckBannedSimulationControlTasks);
}

TEST(BannedSimulationControlTasks, RaiseError) {
  expectError(basePath() / "BannedSimulationControlTasks" / "RaiseError",
              verihogg_lint::LINT_BANNED_SIMULATION_CONTROL_TASKS,
              CheckBannedSimulationControlTasks);
}

TEST(BannedPsprintf, NoError) {
  expectNoErrors(basePath() / "BannedPsprintf" / "NoError",
                 CheckBannedPsprintf);
}

TEST(BannedPsprintf, RaiseError) {
  expectError(basePath() / "BannedPsprintf" / "RaiseError",
              verihogg_lint::LINT_BANNED_PSPRINTF, CheckBannedPsprintf);
}

TEST(BannedDisplayWriteTasks, NoError) {
  expectNoErrors(basePath() / "BannedDisplayWriteTasks" / "NoError",
                 CheckBannedDisplayWriteTasks);
}

TEST(BannedDisplayWriteTasks, RaiseError) {
  expectError(basePath() / "BannedDisplayWriteTasks" / "RaiseError",
              verihogg_lint::LINT_BANNED_DISPLAY_WRITE_TASKS,
              CheckBannedDisplayWriteTasks);
}

TEST(BannedVoid, NoError) {
  expectNoErrors(basePath() / "BannedVoid" / "NoError", CheckBannedVoid);
}

TEST(BannedVoid, RaiseError) {
  expectError(basePath() / "BannedVoid" / "RaiseError",
              verihogg_lint::LINT_BANNED_VOID, CheckBannedVoid);
}

TEST(BannedVoid, RaiseErrorInclude) {
  const fs::path dir = basePath() / "BannedVoid" / "RaiseErrorInclude";
  expectError(dir, verihogg_lint::LINT_BANNED_VOID, CheckBannedVoid,
              {"+incdir+" + dir.string()});
}

TEST(BannedVoid, ReportsEveryIncludedFile) {
  const fs::path dir = basePath() / "BannedVoid" / "RaiseErrorCollision";
  auto symbols = std::make_unique<SL::SymbolTable>();
  auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
  auto [design, fc] = compileFile(dir / "top.sv", symbols.get(), errors.get(),
                                  {"+incdir+" + dir.string()});
  ASSERT_NE(design, nullptr);
  CheckBannedVoid(fc, errors.get(), symbols.get());
  int count = 0;
  for (const auto& err : errors->getErrors()) {
    if (static_cast<int>(err.getType()) ==
        static_cast<int>(verihogg_lint::LINT_BANNED_VOID)) {
      ++count;
    }
  }
  EXPECT_EQ(count, 2);
}

TEST(BannedProgramBlocks, ReportsProgramName) {
  const fs::path path =
      basePath() / "BannedProgramBlocks" / "RaiseError" / "case0.sv";
  auto symbols = std::make_unique<SL::SymbolTable>();
  auto errors = std::make_unique<SL::ErrorContainer>(symbols.get());
  auto [design, fc] = compileFile(path, symbols.get(), errors.get());
  ASSERT_NE(design, nullptr);
  CheckBannedProgramBlocks(fc, errors.get(), symbols.get());
  bool foundNamed = false;
  for (const auto& err : errors->getErrors()) {
    if (static_cast<int>(err.getType()) !=
        static_cast<int>(verihogg_lint::LINT_BANNED_PROGRAM_BLOCKS)) {
      continue;
    }
    const auto& locations = err.getLocations();
    if (!locations.empty() &&
        symbols->getSymbol(locations.front().m_object) == "my_program") {
      foundNamed = true;
    }
  }
  EXPECT_TRUE(foundNamed);
}

auto main(int argc, char** argv) -> int {
  verihogg_lint::RegisterLintRules();
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
