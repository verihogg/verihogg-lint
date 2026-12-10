#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace lint::config {

enum class Severity : std::uint8_t { kError, kWarning, kInfo };

using ParamValue =
    std::variant<bool, int, std::string, std::vector<std::string>>;

struct LintDefaults {
  std::optional<Severity> severity;
  std::vector<std::string> exclude;
};

struct CheckConfig {
  std::optional<bool> enabled;
  std::optional<Severity> severity;
  std::map<std::string, ParamValue> params;

  [[nodiscard]] auto getInt(std::string_view key) const -> std::optional<int> {
    if (auto it = params.find(std::string(key)); it != params.end()) {
      if (auto* val = std::get_if<int>(&it->second)) {
        return *val;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] auto getBool(std::string_view key) const
      -> std::optional<bool> {
    if (auto it = params.find(std::string(key)); it != params.end()) {
      if (auto* val = std::get_if<bool>(&it->second)) {
        return *val;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] auto getString(std::string_view key) const
      -> std::optional<std::string> {
    if (auto it = params.find(std::string(key)); it != params.end()) {
      if (auto* val = std::get_if<std::string>(&it->second)) {
        return *val;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] auto getStringList(std::string_view key) const
      -> std::optional<std::vector<std::string>> {
    if (auto it = params.find(std::string(key)); it != params.end()) {
      if (auto* val = std::get_if<std::vector<std::string>>(&it->second)) {
        return *val;
      }
    }
    return std::nullopt;
  }
};

struct LintConfig {
  std::optional<std::string> profile;
  LintDefaults defaults;
  std::map<std::string, CheckConfig> checks;
};

[[nodiscard]] auto isPathExcluded(const LintDefaults& defaults,
                                  const std::filesystem::path& source_file)
    -> bool;

[[nodiscard]] auto loadLintConfigFile(const std::filesystem::path& path)
    -> LintConfig;

class LintConfigResolver {
 public:
  explicit LintConfigResolver(
      std::optional<std::filesystem::path> explicit_config);
  [[nodiscard]] auto resolve(const std::filesystem::path& source_file)
      -> LintConfig;
  [[nodiscard]] auto resolveForStdin() -> LintConfig;

 private:
  [[nodiscard]] auto resolveFrom(const std::filesystem::path& directory)
      -> LintConfig;
  [[nodiscard]] auto findConfig(const std::filesystem::path& directory)
      -> std::optional<std::filesystem::path>;
  [[nodiscard]] auto loadCached(const std::filesystem::path& path)
      -> LintConfig;

  std::optional<std::filesystem::path> explicit_config_;
  std::map<std::filesystem::path, std::optional<std::filesystem::path>>
      search_cache_;
  std::map<std::filesystem::path, LintConfig> file_cache_;
};

}  // namespace lint::config
