#pragma once

#include <cctype>
#include <string>
#include <string_view>

namespace lint::config {
[[nodiscard]] inline auto normalizeName(std::string_view s) -> std::string {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    out.push_back(c == '-' ? '_'
                           : static_cast<char>(
                                 std::tolower(static_cast<unsigned char>(c))));
  }
  return out;
}

}  // namespace lint::config
