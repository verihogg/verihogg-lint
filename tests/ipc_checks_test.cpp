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
#include "rules/semaphore_extend.h"
#include "rules/wait_order_forbidden.h"
#include "utils/init.h"

namespace fs = std::filesystem;
namespace SL = SURELOG;

auto basePathIPC() -> fs::path {
#ifdef VERIHOGG_TEST_IPC_ROOT
  return fs::path(VERIHOGG_TEST_IPC_ROOT);
#else
  return fs::current_path() / ".." / ".." / "tests" / "IPCChecks";
#endif
}

auto compileIPCFile(const fs::path& path, SL::SymbolTable* symbols,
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

void expectNoErrorsIPC(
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
        compileIPCFile(entry.path(), symbols.get(), errors.get());
    ASSERT_NE(design, nullptr);
    ASSERT_NE(fc, nullptr);
    check(fc, errors.get(), symbols.get());
    errors->printMessages();
    EXPECT_EQ(errors->getErrors().size(), 0);
  }
}

void expectErrorIPC(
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
        compileIPCFile(entry.path(), symbols.get(), errors.get());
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

TEST(SemaphoreExtendTest, NoError) {
  expectNoErrorsIPC(basePathIPC() / "SemaphoreExtend" / "NoError",
                    CheckSemaphoreExtend);
}

TEST(SemaphoreExtendTest, RaiseError) {
  expectErrorIPC(basePathIPC() / "SemaphoreExtend" / "RaiseError",
                 verihogg_lint::LINT_SEMAPHORE_EXTEND, CheckSemaphoreExtend);
}

TEST(WaitOrderForbiddenTest, NoError) {
  expectNoErrorsIPC(basePathIPC() / "WaitOrderForbidden" / "NoError",
                    CheckWaitOrderForbidden);
}

TEST(WaitOrderForbiddenTest, RaiseError) {
  expectErrorIPC(basePathIPC() / "WaitOrderForbidden" / "RaiseError",
                 verihogg_lint::LINT_WAIT_ORDER_FORBIDDEN,
                 CheckWaitOrderForbidden);
}

auto main(int argc, char** argv) -> int {
  ::testing::InitGoogleTest(&argc, argv);
  verihogg_lint::RegisterLintRules();
  return RUN_ALL_TESTS();
}
