#include "zoal_atc/update/version.hpp"

#include "zoal_atc/transport/json_util.hpp"

#include <cstddef>

namespace zoal_atc::update {
namespace {

// Reads one run of one to six digits at `at`, moving it past them.
bool read_number(std::string_view text, std::size_t *at, int *out) {
  int value = 0;
  int digits = 0;
  while (*at < text.size() && text[*at] >= '0' && text[*at] <= '9') {
    if (++digits > 6) {
      return false;
    }
    value = value * 10 + (text[*at] - '0');
    ++*at;
  }
  *out = value;
  return digits > 0;
}

} // namespace

std::optional<Version> parse_version(std::string_view text) {
  std::size_t at = 0;
  if (!text.empty() && (text[0] == 'v' || text[0] == 'V')) {
    at = 1;
  }
  Version version;
  int *const parts[] = {&version.major, &version.minor, &version.patch};
  for (std::size_t i = 0; i < 3; ++i) {
    if (i > 0) {
      if (at >= text.size() || text[at] != '.') {
        return std::nullopt;
      }
      ++at;
    }
    if (!read_number(text, &at, parts[i])) {
      return std::nullopt;
    }
  }
  version.exact = at == text.size();
  // What git describe or a pre-release adds; anything else is not a version.
  if (!version.exact && text[at] != '-' && text[at] != '+') {
    return std::nullopt;
  }
  return version;
}

bool is_newer(const Version &version, const Version &than) {
  if (version.major != than.major) {
    return version.major > than.major;
  }
  if (version.minor != than.minor) {
    return version.minor > than.minor;
  }
  return version.patch > than.patch;
}

std::string version_tag(const Version &version) {
  return "v" + std::to_string(version.major) + "." + std::to_string(version.minor) + "." +
         std::to_string(version.patch);
}

std::optional<std::string> latest_release_tag(const std::string &release_json) {
  auto tag = transport::json_top_string(release_json, "tag_name");
  if (!tag.has_value() || !parse_version(*tag).has_value()) {
    return std::nullopt;
  }
  return tag;
}

} // namespace zoal_atc::update
