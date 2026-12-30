#ifndef ZOAL_ATC_UPDATE_RELEASE_FILES_HPP
#define ZOAL_ATC_UPDATE_RELEASE_FILES_HPP

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The files of a release as the `release` branch publishes them for
// Skunkcrafts Updater (.github/workflows/release.yml): the plugin's own files
// for all three platforms, without the models, listed with their CRC-32 in
// skunkcrafts_updater_whitelist.txt, beside a skunkcrafts_updater.cfg that
// says which version they are.
namespace zoal_atc::update {

struct ReleaseFile {
  std::string path; // relative to the plugin folder, with forward slashes
  std::uint32_t crc32 = 0;
};

// The folder of the plugin folder this build's .xpl lives in: "mac_x64",
// "win_x64" or "lin_x64".
const char *host_platform_dir();

// Whether `path` names a file inside the plugin folder and nothing else:
// relative, forward slashes, no empty, "." or ".." part, no backslash, colon
// or control character. A list fetched from the network is not trusted to
// say where a file is written.
bool is_safe_relative_path(std::string_view path);

// The whitelist's lines, "path|crc32" with the checksum in decimal. A line
// that is not that, or whose path is not safe, is left out.
std::vector<ReleaseFile> parse_whitelist(const std::string &text);

// The files an install on `platform_dir` has: everything but the other
// platforms' folders and the marker file the branch names after its tag.
std::vector<ReleaseFile> files_for_platform(const std::vector<ReleaseFile> &files,
                                            std::string_view platform_dir);

// The "version|v1.9.0" line of a skunkcrafts_updater.cfg.
std::optional<std::string> cfg_version(const std::string &cfg_text);

// CRC-32 as zlib computes it (the whitelist's), of bytes and of a whole file;
// nullopt for a file that cannot be read.
std::uint32_t crc32_of(std::string_view bytes);
std::optional<std::uint32_t> file_crc32(const std::filesystem::path &file);

// `path` as the path of a URL: every byte but letters, digits, "-._~" and
// "/" percent-encoded.
std::string url_path(std::string_view path);

} // namespace zoal_atc::update

#endif // ZOAL_ATC_UPDATE_RELEASE_FILES_HPP
