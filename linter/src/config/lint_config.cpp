#include "config/lint_config.h"

#include <fnmatch.h>
#include <yaml-cpp/yaml.h>

#include <array>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <valijson/adapters/yaml_cpp_adapter.hpp>
#include <valijson/schema.hpp>
#include <valijson/schema_parser.hpp>
#include <valijson/validation_results.hpp>
#include <valijson/validator.hpp>

namespace lint::config {

namespace {

namespace fs = std::filesystem;
using valijson::adapters::YamlCppAdapter;

constexpr std::array<std::string_view, 2> kConfigFileNames = {
    ".verihogg-lint.yaml",
    ".verihogg-lint.yml",
};

constexpr std::string_view kSchemaJson = R"json({
  "$schema": "http://json-schema.org/draft-07/schema#",
  "type": "object",
  "properties": {
    "profile": { "enum": ["default", "strict", "relaxed"] },
    "defaults": {
      "type": "object",
      "properties": {
        "severity": { "enum": ["error", "warning", "info"] },
        "exclude":  { "type": "array", "items": { "type": "string" } }
      },
      "additionalProperties": false
    },
    "checks": {
      "type": "object",
      "additionalProperties": {
        "type": "object",
        "properties": {
          "enabled": {
            "oneOf": [
              { "type": "boolean" },
              { "type": "string", "enum": ["true", "false"] }
            ]
          },
          "severity": { "enum": ["error", "warning", "info"] }
        },
        "additionalProperties": true
      }
    }
  },
  "additionalProperties": false
})json";

[[nodiscard]] auto errorAt(const fs::path& path, const YAML::Mark& mark,
                           std::string_view message) -> std::string {
  return path.string() + ":" + std::to_string(mark.line + 1) + ":" +
         std::to_string(mark.column + 1) + ": " + std::string(message);
}

[[nodiscard]] auto embeddedSchema() -> const valijson::Schema& {
  static const valijson::Schema schema = [] {
    valijson::Schema result;
    const auto node = YAML::Load(std::string(kSchemaJson));
    valijson::SchemaParser parser(valijson::SchemaParser::kDraft7);
    parser.populateSchema(YamlCppAdapter(node), result);
    return result;
  }();
  return schema;
}

[[nodiscard]] auto parseSeverity(std::string_view s)
    -> std::optional<Severity> {
  if (s == "error") {
    return Severity::kError;
  }
  if (s == "warning") {
    return Severity::kWarning;
  }
  if (s == "info") {
    return Severity::kInfo;
  }
  return std::nullopt;
}

[[nodiscard]] auto parseCheckConfig(const YAML::Node& node,
                                    const fs::path& path) -> CheckConfig {
  if (!node.IsMap()) {
    throw std::runtime_error(
        errorAt(path, node.Mark(), "check entry must be a mapping"));
  }
  CheckConfig cfg;
  for (const auto& kv : node) {
    const auto key = kv.first.as<std::string>();
    const auto& value = kv.second;

    if (key == "enabled") {
      if (value.IsScalar()) {
        const auto s = value.Scalar();
        if (s == "true" || s == "1") {
          cfg.enabled = true;
        } else if (s == "false" || s == "0") {
          cfg.enabled = false;
        } else {
          cfg.enabled = value.as<bool>();
        }
      }
    } else if (key == "severity") {
      const auto sev = parseSeverity(value.as<std::string>());
      if (!sev) {
        throw std::runtime_error(
            errorAt(path, value.Mark(),
                    "severity: expected one of error|warning|info"));
      }
      cfg.severity = sev;
    } else {
      if (value.IsScalar()) {
        const auto str_val = value.Scalar();
        try {
          size_t pos = 0;
          int i = std::stoi(str_val, &pos);
          if (pos == str_val.size()) {
            cfg.params[key] = i;
            continue;
          }
        } catch (const std::exception&) {
          // NOLINTNEXTLINE(bugprone-empty-catch)
          (void)0;  // Not an integer, processed as string below.
        }

        if (str_val == "true") {
          cfg.params[key] = true;
          continue;
        }
        if (str_val == "false") {
          cfg.params[key] = false;
          continue;
        }

        cfg.params[key] = str_val;
      } else if (value.IsSequence()) {
        std::vector<std::string> list;
        for (const auto& item : value) {
          list.push_back(item.as<std::string>());
        }
        cfg.params[key] = list;
      }
    }
  }
  return cfg;
}

}  // namespace

auto loadLintConfigFile(const fs::path& path) -> LintConfig {
  YAML::Node root;
  try {
    root = YAML::LoadFile(path.string());
  } catch (const YAML::BadFile&) {
    throw std::runtime_error(path.string() + ": cannot open file");
  } catch (const YAML::ParserException& e) {
    throw std::runtime_error(errorAt(path, e.mark, e.msg));
  }

  {
    valijson::Validator validator;
    valijson::ValidationResults results;
    if (!validator.validate(embeddedSchema(), YamlCppAdapter(root), &results)) {
      valijson::ValidationResults::Error error;
      results.popError(error);
      std::string json_path;
      for (const auto& part : error.context) {
        if (!json_path.empty()) {
          json_path += ".";
        }
        json_path += part;
      }
      throw std::runtime_error(path.string() + ": /" + json_path + ": " +
                               error.description);
    }
  }

  LintConfig config;

  if (const auto p = root["profile"]; p && p.IsScalar()) {
    config.profile = p.as<std::string>();
  }

  if (const auto d = root["defaults"]; d && d.IsMap()) {
    if (const auto s = d["severity"]; s && s.IsScalar()) {
      if (const auto sev = parseSeverity(s.as<std::string>())) {
        config.defaults.severity = sev;
      }
    }
    if (const auto ex = d["exclude"]; ex && ex.IsSequence()) {
      for (const auto& item : ex) {
        if (item.IsScalar()) {
          config.defaults.exclude.push_back(item.as<std::string>());
        }
      }
    }
  }

  if (const auto checks = root["checks"]; checks && checks.IsMap()) {
    for (const auto& kv : checks) {
      config.checks.emplace(kv.first.as<std::string>(),
                            parseCheckConfig(kv.second, path));
    }
  }
  return config;
}

auto isPathExcluded(const LintDefaults& defaults,
                    const std::filesystem::path& source_file) -> bool {
  if (defaults.exclude.empty()) {
    return false;
  }
  const auto path = source_file.generic_string();
  for (const auto& pat : defaults.exclude) {
    if (::fnmatch(pat.c_str(), path.c_str(), FNM_PATHNAME) == 0) {
      return true;
    }
  }
  return false;
}

LintConfigResolver::LintConfigResolver(std::optional<fs::path> explicit_config)
    : explicit_config_(std::move(explicit_config)) {}

auto LintConfigResolver::resolve(const fs::path& source_file) -> LintConfig {
  std::error_code ec;
  const fs::path dir = fs::is_directory(source_file, ec)
                           ? source_file
                           : source_file.parent_path();
  return resolveFrom(dir.empty() ? fs::current_path() : dir);
}

auto LintConfigResolver::resolveForStdin() -> LintConfig {
  return resolveFrom(fs::current_path());
}

auto LintConfigResolver::resolveFrom(const fs::path& directory) -> LintConfig {
  if (explicit_config_) {
    return loadCached(*explicit_config_);
  }

  if (const auto found = findConfig(directory)) {
    return loadCached(*found);
  }

  if (directory != fs::current_path()) {
    if (const auto found_cwd = findConfig(fs::current_path())) {
      return loadCached(*found_cwd);
    }
  }

  return {};
}

auto LintConfigResolver::findConfig(const fs::path& directory)
    -> std::optional<fs::path> {
  std::error_code ec;
  fs::path current = fs::absolute(directory, ec);
  if (ec) {
    return std::nullopt;
  }

  while (true) {
    if (const auto it = search_cache_.find(current);
        it != search_cache_.end()) {
      return it->second;
    }
    for (const auto name : kConfigFileNames) {
      auto candidate = current / name;
      if (fs::is_regular_file(candidate, ec)) {
        search_cache_[current] = candidate;
        return candidate;
      }
    }
    const auto parent = current.parent_path();
    if (parent == current || parent.empty()) {
      search_cache_[current] = std::nullopt;
      return std::nullopt;
    }
    current = parent;
  }
}

auto LintConfigResolver::loadCached(const fs::path& path) -> LintConfig {
  std::error_code ec;
  const auto canonical = fs::weakly_canonical(path, ec);
  const auto key = ec ? path : canonical;
  if (const auto it = file_cache_.find(key); it != file_cache_.end()) {
    return it->second;
  }
  return file_cache_.emplace(key, loadLintConfigFile(key)).first->second;
}

}  // namespace lint::config
