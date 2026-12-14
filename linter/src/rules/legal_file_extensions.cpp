#include "rules/legal_file_extensions.h"

#include <Surelog/Common/FileSystem.h>
#include <Surelog/Common/PathId.h>
#include <Surelog/Design/Design.h>
#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/Error.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <Surelog/SourceCompile/VObjectTypes.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "main/lint_rules.h"
#include "utils/location_utils.h"

namespace SL = SURELOG;

namespace {

constexpr std::array<std::string_view, 2> kAllowedExtensions{".sv", ".svh"};

struct IncludeSite {
  SL::PathId parentFileId;
  const SL::FileContent* parentContent = nullptr;
  SL::NodeId directiveNode;
};

using IncludeMap =
    std::unordered_map<SL::PathId, std::vector<IncludeSite>, SL::PathIdHasher,
                       SL::PathIdEqualityComparer>;

auto IsExtensionAllowed(std::string_view extension) -> bool {
  for (std::string_view allowed : kAllowedExtensions) {
    if (extension == allowed) {
      return true;
    }
  }
  return false;
}

auto GetLowercaseExtension(const std::filesystem::path& filePath)
    -> std::string {
  std::string extension = filePath.extension().string();
  for (char& symbol : extension) {
    symbol =
        static_cast<char>(std::tolower(static_cast<unsigned char>(symbol)));
  }
  return extension;
}

auto NormalizePath(const std::filesystem::path& path) -> std::string {
  return path.lexically_normal().generic_string();
}

auto GetIncludePath(const SL::FileContent* ppFC, SL::NodeId directiveId)
    -> std::string {
  const SL::NodeId pathId =
      ppFC->sl_get(directiveId, SL::VObjectType::ppString);
  if (!pathId) {
    return {};
  }

  std::string path{ppFC->SymName(pathId)};
  if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
    path = path.substr(1, path.size() - 2);
  }
  return path;
}

auto ResolveIncludePath(
    const SL::FileContent* parentContent, std::string_view rawPath,
    const std::unordered_map<std::string, SL::PathId>& knownPaths,
    const std::unordered_set<std::string>& knownDirs,
    SL::FileSystem* fileSystem) -> SL::PathId {
  if (parentContent == nullptr || rawPath.empty()) {
    return SL::BadPathId;
  }

  const std::filesystem::path includePath{std::string(rawPath)};

  const auto findKnown =
      [&knownPaths](const std::filesystem::path& candidate) -> SL::PathId {
    const auto it = knownPaths.find(NormalizePath(candidate));
    return it == knownPaths.end() ? SL::BadPathId : it->second;
  };

  if (includePath.is_absolute()) {
    return findKnown(includePath);
  }

  const std::filesystem::path parentPath{
      std::string(fileSystem->toPath(parentContent->getFileId()))};

  if (parentPath.has_parent_path()) {
    if (const SL::PathId found =
            findKnown(parentPath.parent_path() / includePath);
        found) {
      return found;
    }
  }

  SL::PathIdSet matches;
  for (const std::string& dir : knownDirs) {
    if (const SL::PathId found =
            findKnown(std::filesystem::path{dir} / includePath);
        found) {
      matches.insert(found);
    }
  }

  if (matches.size() == 1) {
    return *matches.begin();
  }

  return SL::BadPathId;
}

auto BuildIncludeGraph(
    SL::Design* design,
    const std::unordered_map<std::string, SL::PathId>& knownPaths,
    const std::unordered_set<std::string>& knownDirs,
    SL::FileSystem* fileSystem) -> IncludeMap {
  IncludeMap parentsByChild;

  for (const auto& [entryFileId, content] : design->getAllPPFileContents()) {
    if (content == nullptr || !content->getRootNode()) {
      continue;
    }

    const std::vector<SL::NodeId> directives = content->sl_collect_all(
        content->getRootNode(), SL::VObjectType::ppInclude_directive);

    for (const SL::NodeId directive : directives) {
      const std::string rawPath = GetIncludePath(content, directive);
      const SL::PathId childId = ResolveIncludePath(
          content, rawPath, knownPaths, knownDirs, fileSystem);

      if (!childId || childId == entryFileId) {
        continue;
      }

      std::vector<IncludeSite>& sites = parentsByChild[childId];
      const bool alreadyPresent =
          std::ranges::any_of(sites, [&](const IncludeSite& site) {
            return site.parentFileId == entryFileId &&
                   site.directiveNode == directive;
          });
      if (alreadyPresent) {
        continue;
      }

      sites.push_back(IncludeSite{entryFileId, content, directive});
    }
  }

  for (auto& [childId, sites] : parentsByChild) {
    std::ranges::sort(
        sites, [fileSystem](const IncludeSite& lhs, const IncludeSite& rhs) {
          const std::string lhsPath{fileSystem->toPath(lhs.parentFileId)};
          const std::string rhsPath{fileSystem->toPath(rhs.parentFileId)};
          if (lhsPath != rhsPath) {
            return lhsPath < rhsPath;
          }
          if (lhs.parentContent->Line(lhs.directiveNode) !=
              rhs.parentContent->Line(rhs.directiveNode)) {
            return lhs.parentContent->Line(lhs.directiveNode) <
                   rhs.parentContent->Line(rhs.directiveNode);
          }
          return lhs.parentContent->Column(lhs.directiveNode) <
                 rhs.parentContent->Column(rhs.directiveNode);
        });
  }

  return parentsByChild;
}

auto BuildIncludeChain(const IncludeMap& parentsByChild, SL::PathId fileId)
    -> std::vector<IncludeSite> {
  std::vector<IncludeSite> chain;
  SL::PathIdSet visited;

  SL::PathId current = fileId;
  while (true) {
    const auto it = parentsByChild.find(current);
    if (it == parentsByChild.end() || it->second.empty()) {
      break;
    }

    const IncludeSite& site = it->second.front();
    if (!visited.insert(site.parentFileId).second) {
      break;
    }

    chain.push_back(site);
    current = site.parentFileId;
  }

  return chain;
}

auto BuildIncludeContext(std::string_view extension,
                         const std::vector<IncludeSite>& chain,
                         SL::FileSystem* fileSystem) -> std::string {
  std::string context{extension};
  if (chain.empty()) {
    return context;
  }

  context += " (included from ";
  bool first = true;
  for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
    if (!first) {
      context += " -> ";
    }
    first = false;
    context += fileSystem->toPath(it->parentFileId);
    context += ":";
    context += std::to_string(it->parentContent->Line(it->directiveNode));
  }
  context += ")";
  return context;
}

void ReportExtensionError(const SL::FileContent* fileContent,
                          const std::vector<IncludeSite>& chain,
                          const std::string& context,
                          SL::ErrorContainer* errors,
                          SL::SymbolTable* symbols) {
  if (fileContent == nullptr || !fileContent->getRootNode() ||
      errors == nullptr || symbols == nullptr) {
    return;
  }

  std::vector<SL::Location> locations;
  locations.push_back(
      GetLocation(fileContent, fileContent->getRootNode(), context, symbols));

  for (const IncludeSite& site : chain) {
    if (site.parentContent == nullptr) {
      continue;
    }
    locations.emplace_back(
        site.parentFileId, site.parentContent->Line(site.directiveNode),
        GetColumnSafe(site.parentContent, site.directiveNode));
  }

  const verihogg_lint::LintId ruleId{
      verihogg_lint::LINT_ILLEGAL_FILE_EXTENSION};
  SL::Error error{ruleId, locations};
  errors->addError(error, false);
}

}  // namespace

void CheckLegalFileExtensions(SL::Design* design, SL::ErrorContainer* errors,
                              SL::SymbolTable* symbols) {
  if (design == nullptr || errors == nullptr || symbols == nullptr) {
    return;
  }

  SL::FileSystem* const fileSystem = SL::FileSystem::getInstance();
  if (fileSystem == nullptr) {
    return;
  }

  struct FileInfo {
    SL::PathId fileId;
    const SL::FileContent* content = nullptr;
  };

  std::map<std::string, FileInfo> files;
  std::unordered_map<std::string, SL::PathId> knownPaths;
  std::unordered_set<std::string> knownDirs;

  const auto collectFiles = [&](const auto& contents) {
    for (const auto& [fileId, content] : contents) {
      if (!fileId) {
        continue;
      }

      const std::string path{fileSystem->toPath(fileId)};
      if (path.empty()) {
        continue;
      }

      const std::filesystem::path fsPath{path};
      const std::string normalizedPath = NormalizePath(fsPath);
      knownPaths.try_emplace(normalizedPath, fileId);
      if (fsPath.has_parent_path()) {
        knownDirs.insert(NormalizePath(fsPath.parent_path()));
      }

      if (content == nullptr || !content->getRootNode()) {
        continue;
      }

      files.try_emplace(normalizedPath, FileInfo{fileId, content});
    }
  };

  collectFiles(design->getAllPPFileContents());
  collectFiles(design->getAllFileContents());

  const IncludeMap parentsByChild =
      BuildIncludeGraph(design, knownPaths, knownDirs, fileSystem);

  for (const auto& [path, file] : files) {
    const std::string extension =
        GetLowercaseExtension(std::filesystem::path{path});
    if (!IsExtensionAllowed(extension)) {
      const std::vector<IncludeSite> chain =
          BuildIncludeChain(parentsByChild, file.fileId);
      const std::string context =
          BuildIncludeContext(extension, chain, fileSystem);
      ReportExtensionError(file.content, chain, context, errors, symbols);
    }
  }
}
