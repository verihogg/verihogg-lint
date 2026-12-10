#include "config/lint_config.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace fs = std::filesystem;

class LintConfigTest : public ::testing::Test {
 protected:
  void SetUp() override {
    test_dir = fs::temp_directory_path() / "verihogg_lint_test";
    fs::create_directories(test_dir);
    config_file = test_dir / ".verihogg-lint.yaml";
  }

  void TearDown() override {
    std::error_code ec;
    fs::remove_all(test_dir, ec);
  }

  void writeConfig(const std::string& content) {
    std::ofstream out(config_file);
    out << content;
    out.close();
  }

  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  fs::path test_dir;
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  fs::path config_file;
};

TEST_F(LintConfigTest, ParsesBasicFields) {
  writeConfig(R"(
profile: strict
defaults:
  severity: warning
  exclude: ["build/*", "third_party/*"]
checks:
  DUPLICATE_CLASS:
    enabled: false
    severity: info
)");

  auto cfg = lint::config::loadLintConfigFile(config_file);

  EXPECT_EQ(cfg.profile, "strict");
  EXPECT_EQ(cfg.defaults.severity, lint::config::Severity::kWarning);
  EXPECT_EQ(cfg.defaults.exclude.size(), 2);
  EXPECT_EQ(cfg.checks.size(), 1);

  auto& cc = cfg.checks.at("DUPLICATE_CLASS");
  EXPECT_EQ(cc.enabled, false);
  EXPECT_EQ(cc.severity, lint::config::Severity::kInfo);
}

TEST_F(LintConfigTest, ParsesCustomParams) {
  writeConfig(R"(
checks:
  SOME_RULE:
    maxChainSize: 10
    allowEmpty: true
    elementKind: [variable, ref_argument]
    customString: "hello"
)");

  auto cfg = lint::config::loadLintConfigFile(config_file);
  auto& cc = cfg.checks.at("SOME_RULE");

  EXPECT_EQ(cc.getInt("maxChainSize"), 10);
  EXPECT_EQ(cc.getBool("allowEmpty"), true);
  EXPECT_EQ(cc.getStringList("elementKind"),
            std::vector<std::string>({"variable", "ref_argument"}));
  EXPECT_EQ(cc.getString("customString"), "hello");
}

TEST_F(LintConfigTest, ThrowsOnSchemaViolation) {
  writeConfig(R"(
checks:
  RULE:
    severity: fatal
)");

  EXPECT_THROW((void)lint::config::loadLintConfigFile(config_file),
               std::runtime_error);
}

TEST_F(LintConfigTest, ResolverSearchesUpwards) {
  writeConfig("profile: strict\n");

  fs::path subdir = test_dir / "rtl" / "sub";
  fs::create_directories(subdir);
  fs::path source_file = subdir / "file.sv";

  lint::config::LintConfigResolver resolver(std::nullopt);
  auto cfg = resolver.resolve(source_file);

  EXPECT_EQ(cfg.profile, "strict");
}

TEST_F(LintConfigTest, ChecksPathExclusion) {
  lint::config::LintDefaults defaults;
  defaults.exclude = {"build/*", "*/tests/*"};

  EXPECT_TRUE(lint::config::isPathExcluded(defaults, "build/main.sv"));
  EXPECT_TRUE(lint::config::isPathExcluded(defaults, "linter/tests/test.sv"));
  EXPECT_FALSE(lint::config::isPathExcluded(defaults, "rtl/main.sv"));
}
