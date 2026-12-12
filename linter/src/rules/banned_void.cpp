#include "rules/banned_void.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Common/NodeId.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Common/SymbolId.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/Error.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/ErrorReporting/ErrorDefinition.h>
#include <Surelog/ErrorReporting/Location.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "main/lint_rules.h"

namespace SL = SURELOG;

namespace {
constexpr std::string_view kBannedToken = "$void";

constexpr std::string_view kStatementSyntaxMsg = "at input '$void'";
constexpr std::string_view kExpressionSyntaxMsg = "at 'void'";

using LineCache = std::vector<std::string>;
using SiteKey = std::tuple<SL::RawPathId, uint32_t, uint32_t>;

auto RawFileId(SL::PathId fileId) -> SL::RawPathId {
  return static_cast<SL::RawPathId>(fileId);
}

auto SiteOf(const SL::FileContent* fileContent, SL::NodeId node) -> SiteKey {
  return {RawFileId(fileContent->getFileId(node)), fileContent->Line(node),
          static_cast<uint32_t>(fileContent->Column(node))};
}

auto ReadSourceLines(const std::string& filepath) -> LineCache {
  LineCache lines;
  if (filepath.empty()) {
    return lines;
  }

  std::ifstream source(filepath);
  if (!source.is_open()) {
    return lines;
  }

  std::string line;
  while (std::getline(source, line)) {
    lines.push_back(std::move(line));
  }
  return lines;
}

auto GetSourceLine(const LineCache& lines, uint32_t line)
    -> const std::string* {
  if (line == 0 || line > lines.size()) {
    return nullptr;
  }
  return &lines.at(line - 1);
}

auto IsIdentifierChar(char chr) -> bool {
  return ((chr >= 'a') && (chr <= 'z')) || ((chr >= 'A') && (chr <= 'Z')) ||
         ((chr >= '0') && (chr <= '9')) || (chr == '_') || (chr == '$');
}

auto StartsWithBannedToken(const std::string& text, uint16_t column) -> bool {
  if (column == 0) {
    return false;
  }

  const auto kStart = static_cast<size_t>(column) - 1;
  if ((kStart + kBannedToken.size()) > text.size()) {
    return false;
  }

  if (std::string_view{text}.substr(kStart, kBannedToken.size()) !=
      kBannedToken) {
    return false;
  }

  const size_t kNext = kStart + kBannedToken.size();
  return (kNext >= text.size()) || !IsIdentifierChar(text.at(kNext));
}

}  // namespace

void CheckBannedVoid(const SL::FileContent* fileContent,
                     SL::ErrorContainer* errors, SL::SymbolTable* symbols) {
  if ((fileContent == nullptr) || (errors == nullptr) || (symbols == nullptr)) {
    return;
  }

  SL::NodeId const kRoot = fileContent->getRootNode();
  if (!kRoot) {
    return;
  }

  const SL::SymbolId kSymbol = symbols->registerSymbol(kBannedToken);

  std::unordered_map<SL::RawPathId, LineCache> lineCache;
  auto linesFor = [&](SL::PathId fileId) -> const LineCache& {
    const SL::RawPathId kRaw = RawFileId(fileId);
    auto [iter, inserted] = lineCache.try_emplace(kRaw);
    if (inserted) {
      iter->second = ReadSourceLines(
          std::string{SL::FileSystem::getInstance()->toPath(fileId)});
    }
    return iter->second;
  };

  std::set<SiteKey> candidateSites;
  std::set<SiteKey> reported;

  auto report = [&](SL::PathId fileId, uint32_t line, uint16_t column) {
    if (!reported.emplace(RawFileId(fileId), line, column).second) {
      return;
    }
    SL::Location const kLocation(fileId, line, column, kSymbol);
    SL::Error lintError(verihogg_lint::LintId(verihogg_lint::LINT_BANNED_VOID),
                        kLocation);
    errors->addError(lintError, false);
  };

  auto examine = [&](SL::NodeId node) {
    candidateSites.insert(SiteOf(fileContent, node));

    const SL::PathId kFileId = fileContent->getFileId(node);
    const uint32_t kLine = fileContent->Line(node);
    const uint16_t kColumn = fileContent->Column(node);

    const std::string* text = GetSourceLine(linesFor(kFileId), kLine);
    if ((text != nullptr) && StartsWithBannedToken(*text, kColumn)) {
      report(kFileId, kLine, kColumn);
    }
  };

  for (SL::NodeId const kNode :
       fileContent->sl_collect_all(kRoot, SL::VObjectType::paStatement_item)) {
    if (!fileContent->Child(kNode)) {
      examine(kNode);
    }
  }

  for (SL::NodeId const kNode :
       fileContent->sl_collect_all(kRoot, SL::VObjectType::paDollar_keyword)) {
    SL::NodeId const kName = fileContent->Sibling(kNode);
    if (!kName ||
        (fileContent->Type(kName) != SL::VObjectType::slStringConst)) {
      examine(kNode);
    }
  }

  const std::vector<SL::Error> kErrors = errors->getErrors();
  for (const SL::Error& error : kErrors) {
    if (error.getType() != SL::ErrorDefinition::PA_SYNTAX_ERROR) {
      continue;
    }
    const std::vector<SL::Location>& kLocations = error.getLocations();
    if (kLocations.empty()) {
      continue;
    }
    const SL::Location& kLocation = kLocations.front();
    const SiteKey kSite{RawFileId(kLocation.m_fileId), kLocation.m_line,
                        static_cast<uint32_t>(kLocation.m_column)};
    if (candidateSites.find(kSite) == candidateSites.end()) {
      continue;
    }
    const std::string_view kMessage = symbols->getSymbol(kLocation.m_object);
    if ((kMessage.find(kStatementSyntaxMsg) != std::string_view::npos) ||
        (kMessage.find(kExpressionSyntaxMsg) != std::string_view::npos)) {
      report(kLocation.m_fileId, kLocation.m_line, kLocation.m_column);
    }
  }
}
