#pragma once

#include <gtest/gtest.h>

#include <filesystem>
#include <functional>
#include <vector>

#include "Surelog/CommandLine/CommandLineParser.h"
#include "Surelog/Design/Design.h"
#include "Surelog/Design/FileContent.h"
#include "Surelog/ErrorReporting/Error.h"
#include "Surelog/ErrorReporting/ErrorContainer.h"
#include "Surelog/SourceCompile/SymbolTable.h"
#include "main/lint_rules.h"

namespace SL = SURELOG;

namespace fs = std::filesystem;

namespace test {

void CheckWithErrorsExpected(
    const fs::path& tests_path, verihogg_lint::LintIdEnum errorIdExpected,
    const std::unordered_set<SURELOG::ErrorDefinition::ErrorType>& ignoreList,
    const std::function<void(const SL::FileContent*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check_func);

void CheckWithNoErrorsExpected(
    const fs::path& tests_path,
    const std::function<void(const SL::FileContent*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check_func);
}  // namespace test

namespace global {

using ErrorValidator = std::function<void(
    const fs::path&, const std::vector<SL::Error>&, SL::SymbolTable*)>;

void CheckWithErrorsExpected(
    const fs::path& tests_path, verihogg_lint::LintIdEnum errorIdExpected,
    const std::unordered_set<SURELOG::ErrorDefinition::ErrorType>& ignoreList,
    const std::function<void(SL::Design*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check_func,
    const ErrorValidator& validator = {});

void CheckWithNoErrorsExpected(
    const fs::path& tests_path,
    const std::function<void(SL::Design*, SL::ErrorContainer*,
                             SL::SymbolTable*)>& check_func);
}  // namespace global
