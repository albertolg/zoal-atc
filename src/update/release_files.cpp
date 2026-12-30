#include "zoal_atc/update/release_files.hpp"

#include "zoal_atc/update/version.hpp"

#include <array>
#include <fstream>

namespace zoal_atc::update {
namespace {

constexpr std::string_view kPlatformDirs[] = {"mac_x64", "win_x64", "lin_x64"};

// Calls `each` with every line of `text`, without its line ending.
template <typename Each> void for_each_line(const std::string &text, Each each) {
  std::size_t at = 0;
  while (at < text.size()) {
    std::size_t end = text.find('\n', at);
    if (end == std::string::npos) {
      end = text.size();
    }
    std::string_view line(text.data() + at, end - at);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }
    each(line);
    at = end + 1;
  }
}

// A checksum as the whitelist writes one: decimal, and no wider than 32 bits.
std::optional<std::uint32_t> parse_crc(std::string_view digits) {
  if (digits.empty() || digits.size() > 10) {
    return std::nullopt;
  }
  std::uint64_t value = 0;
  for (const char c : digits) {
    if (c < '0' || c > '9') {
      return std::nullopt;
    }
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (value > 0xFFFFFFFFull) {
    return std::nullopt;
  }
  return static_cast<std::uint32_t>(value);
}

const std::array<std::uint32_t, 256> &crc_table() {
  static const std::array<std::uint32_t, 256> table = [] {
    std::array<std::uint32_t, 256> out{};
    for (std::uint32_t i = 0; i < 256; ++i) {
      std::uint32_t c = i;
      for (int bit = 0; bit < 8; ++bit) {
        c = (c & 1u) != 0 ? (c >> 1) ^ 0xEDB88320u : c >> 1;
      }
      out[i] = c;
    }
    return out;
  }();
  return table;
}

std::uint32_t crc_update(std::uint32_t crc, const char *data, std::size_t size) {
  const auto &table = crc_table();
  for (std::size_t i = 0; i < size; ++i) {
    crc = (crc >> 8) ^ table[(crc ^ static_cast<unsigned char>(data[i])) & 0xFFu];
  }
  return crc;
}

} // namespace

const char *host_platform_dir() {
#if defined(_WIN32)
  return "win_x64";
#elif defined(__APPLE__)
  return "mac_x64";
#else
  return "lin_x64";
#endif
}

bool is_safe_relative_path(std::string_view path) {
  if (path.empty()) {
    return false;
  }
  for (const char c : path) {
    const auto byte = static_cast<unsigned char>(c);
    if (c == '\\' || c == ':' || byte < 0x20 || byte == 0x7F) {
      return false;
    }
  }
  std::size_t at = 0;
  for (;;) {
    const std::size_t slash = path.find('/', at);
    const std::string_view part =
        path.substr(at, slash == std::string_view::npos ? std::string_view::npos : slash - at);
    if (part.empty() || part == "." || part == "..") {
      return false;
    }
    if (slash == std::string_view::npos) {
      return true;
    }
    at = slash + 1;
  }
}

std::vector<ReleaseFile> parse_whitelist(const std::string &text) {
  std::vector<ReleaseFile> files;
  for_each_line(text, [&files](std::string_view line) {
    const std::size_t bar = line.rfind('|');
    if (bar == std::string_view::npos) {
      return;
    }
    const std::string_view path = line.substr(0, bar);
    const auto crc = parse_crc(line.substr(bar + 1));
    if (crc.has_value() && is_safe_relative_path(path)) {
      files.push_back({std::string(path), *crc});
    }
  });
  return files;
}

std::vector<ReleaseFile> files_for_platform(const std::vector<ReleaseFile> &files,
                                            std::string_view platform_dir) {
  std::vector<ReleaseFile> out;
  for (const ReleaseFile &file : files) {
    const std::string_view path = file.path;
    const std::size_t slash = path.find('/');
    if (slash == std::string_view::npos) {
      // The file the branch names after its tag, which says nothing the
      // config does not and would pile up, one a release.
      if (parse_version(path).has_value()) {
        continue;
      }
    } else {
      const std::string_view top = path.substr(0, slash);
      bool other_platform = false;
      for (const std::string_view dir : kPlatformDirs) {
        other_platform = other_platform || (top == dir && top != platform_dir);
      }
      if (other_platform) {
        continue;
      }
    }
    out.push_back(file);
  }
  return out;
}

std::optional<std::string> cfg_version(const std::string &cfg_text) {
  constexpr std::string_view kKey = "version|";
  std::optional<std::string> found;
  for_each_line(cfg_text, [&found, kKey](std::string_view line) {
    if (found.has_value() || line.substr(0, kKey.size()) != kKey) {
      return;
    }
    line.remove_prefix(kKey.size());
    while (!line.empty() && line.back() == ' ') {
      line.remove_suffix(1);
    }
    found = std::string(line);
  });
  if (found.has_value() && found->empty()) {
    return std::nullopt;
  }
  return found;
}

std::uint32_t crc32_of(std::string_view bytes) {
  return crc_update(0xFFFFFFFFu, bytes.data(), bytes.size()) ^ 0xFFFFFFFFu;
}

std::optional<std::uint32_t> file_crc32(const std::filesystem::path &file) {
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    return std::nullopt;
  }
  std::uint32_t crc = 0xFFFFFFFFu;
  std::array<char, 65536> buffer{};
  while (in) {
    in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    crc = crc_update(crc, buffer.data(), static_cast<std::size_t>(in.gcount()));
  }
  if (in.bad()) {
    return std::nullopt;
  }
  return crc ^ 0xFFFFFFFFu;
}

std::string url_path(std::string_view path) {
  constexpr char kHex[] = "0123456789ABCDEF";
  std::string out;
  out.reserve(path.size());
  for (const char c : path) {
    const auto byte = static_cast<unsigned char>(c);
    const bool plain = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                       c == '-' || c == '.' || c == '_' || c == '~' || c == '/';
    if (plain) {
      out.push_back(c);
    } else {
      out.push_back('%');
      out.push_back(kHex[byte >> 4]);
      out.push_back(kHex[byte & 0xF]);
    }
  }
  return out;
}

} // namespace zoal_atc::update
