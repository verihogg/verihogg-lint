#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "Surelog/Common/FileSystem.h"
#include "main/lint_rules.h"
#include "rules/legal_file_extensions.h"
#include "utils.h"

namespace fs = std::filesystem;

namespace {

auto BasePath() -> const fs::path {
  return fs::current_path() / ".." / ".." / "tests" / "FileChecks";
}

auto FilenameOf(const SL::Location& location) -> std::string {
  const std::string path{
      SL::FileSystem::getInstance()->toPath(location.m_fileId)};
  return std::filesystem::path{path}.filename().string();
}

auto FindExtensionError(const std::vector<SL::Error>& errors)
    -> const SL::Error* {
  const auto expectedType = static_cast<SL::ErrorDefinition::ErrorType>(
      verihogg_lint::LINT_ILLEGAL_FILE_EXTENSION);
  const auto it =
      std::ranges::find_if(errors, [expectedType](const SL::Error& error) {
        return error.getType() == expectedType;
      });
  return it == errors.end() ? nullptr : &*it;
}

void CheckIncludeChain(const fs::path& filePath,
                       const std::vector<SL::Error>& errors,
                       SL::SymbolTable* symbols) {
  const std::string filename = filePath.filename().string();
  const bool isDirectInclude = filename == "main_with_include.sv";
  const bool isTransitiveInclude = filename == "top_transitive.sv";
  if (!isDirectInclude && !isTransitiveInclude) {
    return;
  }

  const SL::Error* const error = FindExtensionError(errors);
  ASSERT_NE(error, nullptr);
  const std::vector<SL::Location>& locations = error->getLocations();

  if (isDirectInclude) {
    ASSERT_EQ(locations.size(), 2U);
    const SL::Location& includedFile = locations.at(0);
    const SL::Location& includeSite = locations.at(1);
    EXPECT_EQ(FilenameOf(includedFile), "legacy.vh");
    EXPECT_EQ(FilenameOf(includeSite), "main_with_include.sv");
    EXPECT_EQ(includeSite.m_line, 1U);

    const std::string context{symbols->getSymbol(includedFile.m_object)};
    EXPECT_NE(context.find("main_with_include.sv:1"), std::string::npos);
    return;
  }

  ASSERT_EQ(locations.size(), 3U);
  const SL::Location& includedFile = locations.at(0);
  const SL::Location& directIncludeSite = locations.at(1);
  const SL::Location& transitiveIncludeSite = locations.at(2);
  EXPECT_EQ(FilenameOf(includedFile), "bad_transitive.vh");
  EXPECT_EQ(FilenameOf(directIncludeSite), "mid_transitive.svh");
  EXPECT_EQ(FilenameOf(transitiveIncludeSite), "top_transitive.sv");
  EXPECT_EQ(directIncludeSite.m_line, 2U);
  EXPECT_EQ(transitiveIncludeSite.m_line, 2U);

  const std::string context{symbols->getSymbol(includedFile.m_object)};
  const std::size_t topPosition = context.find("top_transitive.sv:2");
  const std::size_t midPosition = context.find("mid_transitive.svh:2");
  ASSERT_NE(topPosition, std::string::npos);
  ASSERT_NE(midPosition, std::string::npos);
  EXPECT_LT(topPosition, midPosition);
}

}  // namespace

TEST(IllegalFileExtensionTest, NoError) {
  const fs::path tests_path{BasePath() / "IllegalFileExtension" / "NoError"};

  global::CheckWithNoErrorsExpected(tests_path, CheckLegalFileExtensions);
}

TEST(IllegalFileExtensionTest, RaiseError) {
  const fs::path tests_path{BasePath() / "IllegalFileExtension" / "RaiseError"};

  const std::unordered_set<SURELOG::ErrorDefinition::ErrorType> ignoreList{};

  global::CheckWithErrorsExpected(
      tests_path, verihogg_lint::LINT_ILLEGAL_FILE_EXTENSION, ignoreList,
      CheckLegalFileExtensions, CheckIncludeChain);
}
