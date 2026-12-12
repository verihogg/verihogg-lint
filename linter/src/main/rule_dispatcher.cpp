#include "main/rule_dispatcher.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <uhdm/vpi_user.h>
#include <yaml-cpp/node/convert.h>      // NOLINT(misc-include-cleaner)
#include <yaml-cpp/node/detail/impl.h>  // NOLINT(misc-include-cleaner)
#include <yaml-cpp/node/emit.h>
#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/null.h>
#include <yaml-cpp/parser.h>

#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "config/lint_config.h"
#include "config/normalize.h"

namespace SL = SURELOG;

namespace {

static thread_local std::map<std::string, lint::config::CheckConfig>
    g_current_checks;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

auto GetYamlConfig(const std::filesystem::path& configFile) -> YAML::Node {
  static bool g_warned_no_config = false;

  if (!configFile.empty() && std::filesystem::exists(configFile)) {
    try {
      return YAML::LoadFile(configFile);
    } catch (const std::exception& e) {
      std::cerr << "Bad config file: " << e.what() << "\n";
      return YAML::Node{};
    }
  }

  const std::filesystem::path configPath = DefaultConfigFileName;
  std::filesystem::path currentDir = std::filesystem::current_path();

  while (!std::filesystem::exists(currentDir / configPath)) {
    if (currentDir.parent_path() == currentDir) {
      if (!g_warned_no_config) {
        std::cerr << "No config file\n";
        g_warned_no_config = true;
      }
      return YAML::Node{};
    }
    currentDir = currentDir.parent_path();
  }

  try {
    return YAML::LoadFile(currentDir / configPath);
  } catch (const std::exception& e) {
    std::cerr << "Bad config file: " << e.what() << "\n";
    return YAML::Node{};
  }
}

static constexpr std::string_view checks_key_string = "Checks";

auto BuildSetOfAllSelectedRules() -> std::unordered_set<std::string_view> {
  std::unordered_set<std::string_view> set;
  for (auto& rule : RuleInfo::allRules) {
    set.insert(rule.idName);
  }
  for (auto& rule : RuleInfo::fixableRules) {
    set.insert(rule.idName);
  }
  for (auto& rule : RuleInfo::globalRules) {
    set.insert(rule.idName);
  }
  for (auto& rule : RuleInfo::fixableGlobalRules) {
    set.insert(rule.idName);
  }
  for (auto& rule : RuleInfo::uhdmRules) {
    set.insert(rule.idName);
  }
  return set;
}

auto BuildSetOfSelectedRulesLegacy(const std::filesystem::path& configFile)
    -> std::unordered_set<std::string_view> {
  std::unordered_set<std::string_view> set;
  const auto yaml = GetYamlConfig(configFile);
  const auto checks = yaml[checks_key_string];
  if (!checks.IsDefined() || !checks.IsSequence()) {
    return BuildSetOfAllSelectedRules();
  }
  for (auto& check : checks) {
    const auto name = check.as<std::string_view>();
    set.insert(name);
  }
  return set;
}

auto BuildNormalizedNameIndex()
    -> std::unordered_map<std::string, std::string_view> {
  std::unordered_map<std::string, std::string_view> m;
  auto addAll = [&m](const auto& rules) {
    for (const auto& r : rules) {
      m.emplace(lint::config::normalizeName(r.idName), r.idName);
    }
  };
  addAll(RuleInfo::allRules);
  addAll(RuleInfo::fixableRules);
  addAll(RuleInfo::globalRules);
  addAll(RuleInfo::fixableGlobalRules);
  addAll(RuleInfo::uhdmRules);
  return m;
}

auto EnabledRulesForProfile(std::string_view profile)
    -> std::unordered_set<std::string_view> {
  std::unordered_set<std::string_view> out;
  auto addAll = [&out](const auto& rules) {
    for (const auto& r : rules) {
      out.insert(r.idName);
    }
  };

  if (profile == "relaxed") {
    auto addRelaxed = [&out](const auto& rules) {
      for (const auto& r : rules) {
        if (std::string_view(r.idName).find("DUPLICATE") !=
            std::string_view::npos) {
          out.insert(r.idName);
        }
      }
    };
    addRelaxed(RuleInfo::allRules);
    addRelaxed(RuleInfo::fixableRules);
    addRelaxed(RuleInfo::globalRules);
    addRelaxed(RuleInfo::fixableGlobalRules);
    addRelaxed(RuleInfo::uhdmRules);
  } else {
    addAll(RuleInfo::allRules);
    addAll(RuleInfo::fixableRules);
    addAll(RuleInfo::globalRules);
    addAll(RuleInfo::fixableGlobalRules);
    addAll(RuleInfo::uhdmRules);
  }
  return out;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
auto BuildSetOfSelectedRulesForFile(const std::filesystem::path& configFile,
                                    const std::filesystem::path& sourceFile)
    -> std::unordered_set<std::string_view> {
  try {
    std::optional<std::filesystem::path> explicit_cfg;
    if (!configFile.empty()) {
      explicit_cfg = configFile;
    }

    lint::config::LintConfigResolver resolver(explicit_cfg);
    const auto cfg = resolver.resolve(sourceFile);

    g_current_checks = cfg.checks;

    if (lint::config::isPathExcluded(cfg.defaults, sourceFile)) {
      return {};
    }

    if (!explicit_cfg.has_value() && !cfg.profile && cfg.checks.empty()) {
      return BuildSetOfSelectedRulesLegacy(configFile);
    }

    auto set = cfg.profile ? EnabledRulesForProfile(*cfg.profile)
                           : BuildSetOfAllSelectedRules();

    const auto name_index = BuildNormalizedNameIndex();
    for (const auto& [name, cc] : cfg.checks) {
      if (!cc.enabled) {
        continue;
      }
      if (auto it = name_index.find(lint::config::normalizeName(name));
          it != name_index.end()) {
        if (*cc.enabled) {
          set.insert(it->second);
        } else {
          set.erase(it->second);
        }
      }
    }
    return set;
  } catch (const std::exception& e) {
    std::cerr << "Error building rule set: " << e.what() << "\n";
  }

  return BuildSetOfSelectedRulesLegacy(configFile);
}

}  // namespace

auto GetCurrentRuleConfig(std::string_view rule_name)
    -> const lint::config::CheckConfig* {
  if (auto it = g_current_checks.find(std::string(rule_name));
      it != g_current_checks.end()) {
    return &it->second;
  }
  return nullptr;
}

static void CommitDiags(std::vector<LintDiagnostic>& diags,
                        std::string_view ruleName, AutofixContext* autofix) {
  if (autofix == nullptr) {
    return;
  }
  for (auto& d : diags) {
    d.rule_id = std::string(ruleName);

    if (autofix->collector != nullptr) {
      autofix->collector->add(d);
    }

    if (autofix->replacements != nullptr && autofix->source_mgr != nullptr) {
      for (const auto& fix : d.fixes) {
        try {
          Replacement r = fixItToReplacement(fix, *autofix->source_mgr);
          r.rule_id = d.rule_id;

          std::string conflict_msg;
          if (!autofix->replacements->add(r, &conflict_msg)) {
            std::cerr << "autofix: skipped conflicting fix [" << d.rule_id
                      << "] at " << d.filepath << ":" << d.line << ":" << d.col
                      << " — " << conflict_msg << "\n";
          }
        } catch (const std::exception& e) {
          std::cerr << "autofix: cannot convert fix [" << d.rule_id << "] at "
                    << d.filepath << ":" << d.line << " — " << e.what() << "\n";
        }
      }
    }
  }
}

void RunAllRules(const SL::FileContent* fileContent, SL::ErrorContainer* errors,
                 SL::SymbolTable* symbols,
                 const std::unordered_set<std::string_view>& ruleSet) {
  for (const auto& rule : RuleInfo::allRules) {
    if (ruleSet.find(rule.idName) == ruleSet.end() && rule.check != nullptr) {
      continue;
    }
    rule.check(fileContent, errors, symbols);
  }
}

static void RunFixableRulesOnFile(
    const SL::FileContent* fC, SL::ErrorContainer* errors,
    SL::SymbolTable* symbols,
    const std::unordered_set<std::string_view>& ruleSet,
    AutofixContext* autofix) {
  if (autofix != nullptr && autofix->source_mgr != nullptr) {
    if (!autofix->source_mgr->loadFile(fC->getFileId())) {
      std::cerr
          << "autofix: warning: cannot load file for offset computation\n";
    }
  }

  FixSourceManager empty_sm;
  FixSourceManager& sm = (autofix != nullptr && autofix->source_mgr != nullptr)
                             ? *autofix->source_mgr
                             : empty_sm;

  for (const auto& rule : RuleInfo::fixableRules) {
    if (ruleSet.find(rule.idName) == ruleSet.end() && rule.check != nullptr) {
      continue;
    }

    std::vector<LintDiagnostic> diags;
    try {
      diags = rule.check(fC, errors, symbols, sm);
    } catch (const std::exception& e) {
      std::cerr << "lint: rule [" << rule.idName
                << "] threw exception: " << e.what()
                << "\nlint: skipping rule for this file\n";
      continue;
    } catch (...) {
      std::cerr << "lint: rule [" << rule.idName
                << "] threw unknown exception; skipping\n";
      continue;
    }
    CommitDiags(diags, rule.idName, autofix);
  }
}

static void RunFixableGlobalRules(
    SL::Design* design, SL::ErrorContainer* errors, SL::SymbolTable* symbols,
    const std::unordered_set<std::string_view>& ruleSet,
    AutofixContext* autofix) {
  FixSourceManager empty_sm;
  FixSourceManager& sm = (autofix != nullptr && autofix->source_mgr != nullptr)
                             ? *autofix->source_mgr
                             : empty_sm;

  if (autofix != nullptr && autofix->source_mgr != nullptr) {
    for (auto& [name, fC] : design->getAllFileContents()) {
      if (fC != nullptr) {
        if (!sm.loadFile(fC->getFileId())) {
          std::cerr
              << "autofix: warning: cannot load file for offset computation\n";
        }
      }
    }
  }

  for (const auto& rule : RuleInfo::fixableGlobalRules) {
    if (ruleSet.find(rule.idName) == ruleSet.end() && rule.check != nullptr) {
      continue;
    }

    std::vector<LintDiagnostic> diags;
    try {
      diags = rule.check(design, errors, symbols, sm);
    } catch (const std::exception& e) {
      std::cerr << "lint: rule [" << rule.idName
                << "] threw exception: " << e.what()
                << "\nlint: skipping rule\n";
      continue;
    } catch (...) {
      std::cerr << "lint: rule [" << rule.idName
                << "] threw unknown exception; skipping\n";
      continue;
    }

    CommitDiags(diags, rule.idName, autofix);
  }
}

void RunAllRulesOnDesign(SL::Design* design, const vpiHandle& uhdmDesign,
                         SL::ErrorContainer* errors, SL::SymbolTable* symbols,
                         const std::filesystem::path& configFile,
                         AutofixContext* autofix,
                         std::optional<std::filesystem::path> uvmDir,
                         std::filesystem::path globalConfigDir) {
  if (design == nullptr) {
    return;
  }

  if (globalConfigDir.empty()) {
    globalConfigDir = std::filesystem::current_path();
  }

  const auto kGlobalRuleSet =
      BuildSetOfSelectedRulesForFile(configFile, globalConfigDir);

  for (auto& [name, fileContent] : design->getAllFileContents()) {
    if (fileContent == nullptr) {
      continue;
    }
    if (uvmDir.has_value()) {
      const std::filesystem::path filePath =
          SL::FileSystem::getInstance()->toPath(name);
      std::error_code ec;
      const auto rel = std::filesystem::relative(filePath, *uvmDir, ec);
      if (!ec && !rel.empty() && rel.native().front() != '.') {
        continue;
      }
    }

    const auto fileRuleSet = BuildSetOfSelectedRulesForFile(
        configFile, SL::FileSystem::getInstance()->toPath(name));

    RunAllRules(fileContent, errors, symbols, fileRuleSet);
    RunFixableRulesOnFile(fileContent, errors, symbols, fileRuleSet, autofix);
  }

  BuildSetOfSelectedRulesForFile(configFile, globalConfigDir);

  for (const auto& rule : RuleInfo::globalRules) {
    if (kGlobalRuleSet.find(rule.idName) == kGlobalRuleSet.end() &&
        rule.check != nullptr) {
      continue;
    }
    rule.check(design, errors, symbols);
  }

  RunFixableGlobalRules(design, errors, symbols, kGlobalRuleSet, autofix);

  for (const auto& rule : RuleInfo::uhdmRules) {
    if (kGlobalRuleSet.find(rule.idName) == kGlobalRuleSet.end() &&
        rule.check != nullptr) {
      continue;
    }
    rule.check(uhdmDesign, errors, symbols);
  }
}
