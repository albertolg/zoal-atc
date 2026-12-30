#ifndef ZOAL_ATC_UPDATE_VERSION_HPP
#define ZOAL_ATC_UPDATE_VERSION_HPP

#include <optional>
#include <string>
#include <string_view>

// The plugin's version is its release tag: v1.9.0 on GitHub, 1.9.0 in the
// build. A build between tags carries what `git describe` adds to the last
// one (1.9.0-3-gf48a42f), and one with no tag to describe says "dev".
namespace zoal_atc::update {

struct Version {
  int major = 0;
  int minor = 0;
  int patch = 0;
  // Nothing follows the three numbers: this is a release as it was tagged,
  // not a build made somewhere after one.
  bool exact = false;
};

// "v1.9.0", "1.9.0" and "1.9.0-3-gf48a42f-dirty" are versions; "dev", "1.9"
// and "" are not. Each number is at most six digits.
std::optional<Version> parse_version(std::string_view text);

// Whether `version` is a later release than `than`, by its three numbers
// alone: a build made after v1.9.0 is not older than v1.9.0.
bool is_newer(const Version &version, const Version &than);

// "v1.9.0", the way the tag is written.
std::string version_tag(const Version &version);

// The tag of a release as GitHub's API describes one (the top-level
// "tag_name" of GET /repos/{owner}/{repo}/releases/latest), or nullopt when
// the text is not that.
std::optional<std::string> latest_release_tag(const std::string &release_json);

} // namespace zoal_atc::update

#endif // ZOAL_ATC_UPDATE_VERSION_HPP
