#include "test_support.hpp"
#include "zoal_atc/update/release_files.hpp"
#include "zoal_atc/update/version.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using test::expect_eq;
using test::expect_true;

namespace {

using namespace zoal_atc::update;

// The version is the tag, with or without its v, and whatever git describe
// adds to it is a build made after that release.
void test_parse_version() {
  for (const char *text : {"v1.9.0", "1.9.0", "V1.9.0"}) {
    const auto v = parse_version(text);
    expect_true(v.has_value() && v->major == 1 && v->minor == 9 && v->patch == 0 && v->exact,
                std::string("a release: ") + text);
  }
  for (const char *text : {"1.9.0-3-gf48a42f-dirty", "v1.9.0-dirty", "1.9.0+build"}) {
    const auto v = parse_version(text);
    expect_true(v.has_value() && v->major == 1 && v->minor == 9 && v->patch == 0 && !v->exact,
                std::string("a build after a release: ") + text);
  }
  const auto big = parse_version("v12.345.678901");
  expect_true(big.has_value() && big->major == 12 && big->minor == 345 && big->patch == 678901,
              "numbers of several digits");
  for (const char *text :
       {"dev", "", "v", "1.9", "1.9.", "1..0", "1.9.0.1", "1.9.0x", "v1.2.3456789", "x1.9.0"}) {
    expect_true(!parse_version(text).has_value(), std::string("not a version: [") + text + "]");
  }
}

// 1.10 is after 1.9: the numbers are compared as numbers, and only they are.
void test_is_newer() {
  expect_true(is_newer({1, 10, 0, true}, {1, 9, 9, true}), "1.10.0 is after 1.9.9");
  expect_true(is_newer({2, 0, 0, true}, {1, 99, 99, true}), "2.0.0 is after 1.99.99");
  expect_true(is_newer({1, 9, 1, true}, {1, 9, 0, true}), "a patch is after");
  expect_true(!is_newer({1, 9, 0, true}, {1, 9, 0, true}), "the same release is not newer");
  expect_true(!is_newer({1, 9, 0, true}, {1, 10, 0, true}), "an older one is not newer");
  expect_true(!is_newer({1, 9, 0, false}, {1, 9, 0, true}), "a build past a tag is not newer");
  expect_true(!is_newer({1, 9, 0, true}, {1, 9, 0, false}), "nor older than it");
  expect_eq(version_tag({1, 10, 0, true}), "v1.10.0", "the tag as it is written");
}

// GitHub's release has the tag at its top level; an object inside it with a
// key of the same name must not answer for it.
void test_latest_release_tag() {
  expect_eq(latest_release_tag(
                R"({"url":"u","author":{"login":"x","tag_name":"v0.0.1"},"tag_name":"v1.10.0"})")
                .value_or("<none>"),
            "v1.10.0", "the release's own tag");
  expect_true(!latest_release_tag(R"({"author":{"tag_name":"v0.0.1"}})").has_value(),
              "a nested tag_name is not the release's");
  expect_true(!latest_release_tag(R"({"tag_name":"nightly"})").has_value(),
              "a tag that is not a version");
  expect_true(!latest_release_tag(R"({"tag_name":""})").has_value(), "an empty tag");
  expect_true(!latest_release_tag(R"({"message":"API rate limit exceeded"})").has_value(),
              "an error answer");
  expect_true(!latest_release_tag("not json").has_value(), "not JSON at all");
}

// A list from the network never says where a file is written outside the
// plugin folder.
void test_safe_paths() {
  for (const char *path : {"mac_x64/zoal-atc.xpl", "README.txt", "Resources/xpmp2/Doc 8643.txt"}) {
    expect_true(is_safe_relative_path(path), std::string("safe: ") + path);
  }
  for (const char *path : {"", "../x", "a/../b", "a/..", "./a", "/abs", "a//b", "a/", "C:/x",
                           "a\\b", "a\nb", ".", ".."}) {
    expect_true(!is_safe_relative_path(path), std::string("not safe: [") + path + "]");
  }
}

void test_parse_whitelist() {
  const auto files = parse_whitelist("README.txt|2209039245\r\n"
                                     "mac_x64/zoal-atc.xpl|3026427263\n"
                                     "\n"
                                     "../evil|1\n"
                                     "bad line\n"
                                     "x|notanumber\n"
                                     "big|99999999999\n"
                                     "wide|4294967296\n"
                                     "odd|name.txt|7");
  expect_true(files.size() == 3, "only the well-formed, safe lines are kept");
  if (files.size() == 3) {
    expect_eq(files[0].path, "README.txt", "a CRLF line");
    expect_true(files[0].crc32 == 2209039245u, "its checksum");
    expect_eq(files[1].path, "mac_x64/zoal-atc.xpl", "an LF line");
    expect_true(files[1].crc32 == 3026427263u, "its checksum");
    expect_eq(files[2].path, "odd|name.txt", "the checksum follows the last bar");
    expect_true(files[2].crc32 == 7u, "with no newline after it");
  }
  expect_true(parse_whitelist("").empty(), "an empty list");
}

// An install has one platform's folder; the other two are not fetched into it.
void test_files_for_platform() {
  const std::vector<ReleaseFile> all = {
      {"README.txt", 1},
      {"mac_x64/zoal-atc.xpl", 2},
      {"win_x64/zoal-atc.xpl", 3},
      {"lin_x64/a.so", 4},
      {"v1.8.0", 5},
      {"fonts/Inter-Bold.ttf", 6},
      {"docs/mac_x64/note.txt", 7},
  };
  const auto mac = files_for_platform(all, "mac_x64");
  expect_true(mac.size() == 4, "this platform's and the shared files");
  if (mac.size() == 4) {
    expect_eq(mac[0].path, "README.txt", "in the list's order");
    expect_eq(mac[1].path, "mac_x64/zoal-atc.xpl", "this platform's plugin");
    expect_eq(mac[2].path, "fonts/Inter-Bold.ttf", "a shared file");
    expect_eq(mac[3].path, "docs/mac_x64/note.txt", "a platform's name deeper down is a folder");
  }
  const auto win = files_for_platform(all, "win_x64");
  expect_true(win.size() == 4 && win[1].path == "win_x64/zoal-atc.xpl", "the same for Windows");
}

void test_cfg_version() {
  expect_eq(cfg_version("zone|custom\nversion|v1.8.0\r\nname|ZOAL ATC\n").value_or("<none>"),
            "v1.8.0", "the version line");
  expect_eq(cfg_version("version|v1.8.0  ").value_or("<none>"), "v1.8.0", "trailing spaces");
  expect_true(!cfg_version("zone|custom\n").has_value(), "no version line");
  expect_true(!cfg_version("version|\n").has_value(), "an empty version");
  expect_true(!cfg_version("old_version|v1.0.0\n").has_value(), "a key that only ends in it");
}

// The whitelist's checksum is zlib's CRC-32, so these must agree with it.
void test_crc32() {
  expect_true(crc32_of("123456789") == 0xCBF43926u, "the CRC-32 check value");
  expect_true(crc32_of("") == 0u, "of nothing");
  const auto file = std::filesystem::temp_directory_path() / "zoal-atc-update-files-crc.bin";
  // Longer than one read, so the running checksum is carried across chunks.
  const std::string bytes(200000, 'z');
  {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << bytes;
  }
  const auto got = file_crc32(file);
  expect_true(got.has_value() && *got == crc32_of(bytes), "a file's is its bytes'");
  std::filesystem::remove(file);
  expect_true(!file_crc32(file).has_value(), "a file that is not there has none");
}

void test_url_path() {
  expect_eq(url_path("Resources/xpmp2/Doc 8643.txt"), "Resources/xpmp2/Doc%208643.txt", "a space");
  expect_eq(url_path("a+b/c~d_e-f.g"), "a%2Bb/c~d_e-f.g", "a plus, and what is left alone");
  expect_eq(url_path("caf\xC3\xA9"), "caf%C3%A9", "bytes past ASCII");
}

} // namespace

int main() {
  test_parse_version();
  test_is_newer();
  test_latest_release_tag();
  test_safe_paths();
  test_parse_whitelist();
  test_files_for_platform();
  test_cfg_version();
  test_crc32();
  test_url_path();
  return test::result();
}
