#include "zoal_atc/update/updater.hpp"

#include "zoal_atc/update/release_files.hpp"
#include "zoal_atc/update/version.hpp"

#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>
#include <utility>

namespace zoal_atc::update {
namespace {

namespace fs = std::filesystem;

// Everything the updater keeps is under update/ in the plugin folder: what it
// is downloading, and the record of what it last installed.
constexpr const char *kWorkDir = "update";
constexpr const char *kStagingDir = "staging";
constexpr const char *kRecordName = "installed.txt";
constexpr const char *kLatestName = "latest.json";
// A replaced file is renamed to this beside itself. Windows will not delete a
// DLL that is loaded, but it will rename one.
constexpr const char *kAsideSuffix = ".old";
constexpr const char *kCfgName = "skunkcrafts_updater.cfg";
constexpr const char *kWhitelistName = "skunkcrafts_updater_whitelist.txt";
// The .xpl's name inside its platform folder (scripts/package-release.sh).
constexpr const char *kPluginBinary = "zoal-atc.xpl";

std::optional<std::string> slurp(const fs::path &file) {
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    return std::nullopt;
  }
  return std::string(std::istreambuf_iterator<char>(in), {});
}

bool spit(const fs::path &file, const std::string &text) {
  std::error_code error;
  fs::create_directories(file.parent_path(), error);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  out << text;
  out.close();
  return !out.fail();
}

// The whitelist's paths are UTF-8 with forward slashes.
fs::path inside(const fs::path &folder, const std::string &relative) {
  return folder / fs::u8path(relative);
}

fs::path aside_of(const fs::path &target) {
  fs::path aside = target;
  aside += kAsideSuffix;
  return aside;
}

// One file moved into the plugin folder, and what it took the place of.
struct Moved {
  fs::path target;
  bool replaced = false;
};

// Puts back what move_into_place did, newest first.
void move_back(const std::vector<Moved> &moved) {
  std::error_code error;
  for (auto it = moved.rbegin(); it != moved.rend(); ++it) {
    fs::remove(it->target, error);
    if (it->replaced) {
      fs::rename(aside_of(it->target), it->target, error);
    }
  }
}

// move_into_place moves every staged file over the installed one. A file that
// is there is renamed aside first, never written into: the running plugin
// keeps the bytes it loaded, and a half-written .xpl can never be what
// X-Plane finds. All of them or none: a failure part-way puts the earlier
// ones back, since a new plugin beside an old runtime is worse than either.
bool move_into_place(const fs::path &root, const fs::path &staging,
                     const std::vector<std::string> &paths, std::vector<std::string> *replaced,
                     std::string *why) {
  std::vector<Moved> moved;
  for (const std::string &path : paths) {
    const fs::path target = inside(root, path);
    const fs::path aside = aside_of(target);
    std::error_code error;
    fs::create_directories(target.parent_path(), error);
    Moved one{target, fs::exists(target, error)};
    if (one.replaced) {
      fs::remove(aside, error);
      fs::rename(target, aside, error);
      if (error) {
        *why = "cannot move " + path + " aside: " + error.message();
        move_back(moved);
        return false;
      }
    }
    fs::rename(inside(staging, path), target, error);
    if (error) {
      *why = "cannot put the new " + path + " in place: " + error.message();
      std::error_code ignored;
      if (one.replaced) {
        fs::rename(aside, target, ignored);
      }
      move_back(moved);
      return false;
    }
    moved.push_back(one);
  }
  for (const Moved &one : moved) {
    if (!one.replaced) {
      continue;
    }
    // Gone at once where the system allows it; where it does not (a loaded
    // DLL on Windows) the next start clears it, from the record.
    std::error_code error;
    fs::remove(aside_of(one.target), error);
    replaced->push_back(one.target.lexically_relative(root).generic_u8string());
  }
  return true;
}

bool same_release(const Version &a, const Version &b) {
  return a.major == b.major && a.minor == b.minor && a.patch == b.patch;
}

} // namespace

UpdateNotice notice_for(const UpdateStatus &status, const std::optional<InstalledUpdate> &updated) {
  switch (status.state) {
  case UpdateStatus::State::available:
    return {UpdateNotice::Kind::available, status.latest};
  case UpdateStatus::State::downloading:
    return {UpdateNotice::Kind::downloading, status.latest};
  case UpdateStatus::State::installed:
    return {UpdateNotice::Kind::restart, status.latest};
  case UpdateStatus::State::unknown:
  case UpdateStatus::State::current:
    break;
  }
  if (updated.has_value()) {
    return {UpdateNotice::Kind::updated, updated->to};
  }
  return {};
}

std::optional<InstalledUpdate> finish_installed_update(const fs::path &plugin_root,
                                                       std::string_view running_version,
                                                       std::vector<std::string> *messages) {
  const fs::path record = plugin_root / kWorkDir / kRecordName;
  const auto text = slurp(record);
  if (!text.has_value()) {
    return std::nullopt;
  }
  InstalledUpdate update;
  std::istringstream lines(*text);
  std::string line;
  std::error_code error;
  while (std::getline(lines, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    const std::size_t bar = line.find('|');
    if (bar == std::string::npos) {
      continue;
    }
    const std::string key = line.substr(0, bar);
    const std::string value = line.substr(bar + 1);
    if (key == "from") {
      update.from = value;
    } else if (key == "to") {
      update.to = value;
    } else if (key == "replaced" && is_safe_relative_path(value)) {
      fs::remove(aside_of(inside(plugin_root, value)), error);
    }
  }
  // Read once: the notice is for the first start on the new version.
  fs::remove(record, error);
  const auto running = parse_version(running_version);
  const auto installed = parse_version(update.to);
  if (running.has_value() && installed.has_value() && same_release(*running, *installed)) {
    if (messages != nullptr) {
      messages->push_back("updated from " + update.from + " to " + update.to);
    }
    return update;
  }
  if (messages != nullptr) {
    messages->push_back("an update to " + update.to + " was installed, but this is " +
                        std::string(running_version));
  }
  return std::nullopt;
}

Updater::Updater(fs::path plugin_root, std::string running_version,
                 std::unique_ptr<models::Fetcher> fetcher, Options options)
    : root_(std::move(plugin_root)), running_(std::move(running_version)),
      fetcher_(std::move(fetcher)), options_(std::move(options)) {
  if (options_.platform_dir.empty()) {
    options_.platform_dir = host_platform_dir();
  }
}

Updater::Updater(fs::path plugin_root, std::string running_version,
                 std::unique_ptr<models::Fetcher> fetcher)
    : Updater(std::move(plugin_root), std::move(running_version), std::move(fetcher), Options{}) {}

Updater::~Updater() {
  cancel_.store(true);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    woken_ = true;
  }
  wake_.notify_all();
  if (thread_.joinable()) {
    thread_.join();
  }
}

void Updater::start() {
  if (thread_.joinable()) {
    return;
  }
  thread_ = std::thread([this] { run(); });
}

void Updater::run_once() {
  check();
  install_if_due();
}

void Updater::set_auto_install(bool on) {
  auto_install_.store(on);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    woken_ = true;
  }
  wake_.notify_all();
}

UpdateStatus Updater::status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return status_;
}

std::vector<std::string> Updater::take_messages() {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<std::string> out;
  out.swap(messages_);
  return out;
}

void Updater::set(UpdateStatus::State state, const std::string &latest) {
  std::lock_guard<std::mutex> lock(mutex_);
  status_.state = state;
  status_.latest = latest;
}

void Updater::say(std::string message) {
  std::lock_guard<std::mutex> lock(mutex_);
  messages_.push_back(std::move(message));
}

void Updater::run() {
  auto next_check = std::chrono::steady_clock::now();
  while (!cancel_.load()) {
    if (std::chrono::steady_clock::now() >= next_check) {
      check();
      next_check = std::chrono::steady_clock::now() + options_.interval;
    }
    // Also reached when auto-install is switched on between checks: what the
    // last check found is installed without asking GitHub again.
    install_if_due();
    std::unique_lock<std::mutex> lock(mutex_);
    wake_.wait_until(lock, next_check, [this] { return woken_; });
    woken_ = false;
  }
}

// check asks GitHub for the latest release and says where this build stands.
// No answer leaves the status as it was: a machine that is offline for one
// check does not forget what the last one found.
void Updater::check() {
  const fs::path work = root_ / kWorkDir;
  const fs::path answer = work / kLatestName;
  std::error_code error;
  // Never resumed: the fetcher continues a file that is there, and this one
  // is whole or worthless.
  fs::remove(answer, error);
  std::string why;
  const bool fetched =
      fetcher_->fetch({{options_.latest_release_url, answer}}, work, cancel_, nullptr, &why);
  const std::string body = slurp(answer).value_or(std::string());
  fs::remove(answer, error);
  if (cancel_.load()) {
    return;
  }
  if (!fetched) {
    say("could not ask GitHub for the latest release: " + why);
    return;
  }
  const auto tag = latest_release_tag(body);
  if (!tag.has_value()) {
    say("GitHub's answer names no release");
    return;
  }
  const UpdateStatus before = status();
  if (before.state == UpdateStatus::State::installed && before.latest == *tag) {
    return;
  }
  const auto latest = parse_version(*tag);
  const auto running = parse_version(running_);
  // A build with no version to compare ("dev") is never told it is behind.
  if (!latest.has_value() || !running.has_value() || !is_newer(*latest, *running)) {
    set(UpdateStatus::State::current, *tag);
    return;
  }
  set(UpdateStatus::State::available, *tag);
  if (before.state != UpdateStatus::State::available || before.latest != *tag) {
    say(*tag + " is out; this is " + running_);
  }
}

void Updater::install_if_due() {
  if (!auto_install_.load() || cancel_.load()) {
    return;
  }
  const UpdateStatus now = status();
  if (now.state != UpdateStatus::State::available) {
    return;
  }
  const auto running = parse_version(running_);
  if (!running.has_value() || !running->exact) {
    // Somebody built this one themselves; a release is not put over it.
    if (!told_local_build_) {
      told_local_build_ = true;
      say("this is a local build (" + running_ + "), so " + now.latest +
          " is not installed over it");
    }
    return;
  }
  set(UpdateStatus::State::downloading, now.latest);
  std::string why;
  if (install(now.latest, &why)) {
    set(UpdateStatus::State::installed, now.latest);
    say(now.latest + " is installed; X-Plane uses it the next time it starts");
    return;
  }
  // Still only announced. It is tried again at the next check.
  set(UpdateStatus::State::available, now.latest);
  if (!cancel_.load()) {
    say(now.latest + " was not installed: " + why);
  }
}

bool Updater::install(const std::string &tag, std::string *why) {
  const fs::path work = root_ / kWorkDir;
  const fs::path staging = work / kStagingDir;
  std::error_code error;
  fs::remove_all(staging, error);

  // What the branch holds, and which release it is. The branch is pushed a
  // little after the release is published, so it can still be the last one.
  const fs::path cfg_file = staging / kCfgName;
  const fs::path list_file = staging / kWhitelistName;
  if (!fetcher_->fetch({{options_.release_branch_url + kCfgName, cfg_file},
                        {options_.release_branch_url + kWhitelistName, list_file}},
                       work, cancel_, nullptr, why)) {
    fs::remove_all(staging, error);
    return false;
  }
  const std::string cfg = slurp(cfg_file).value_or(std::string());
  const std::string list = slurp(list_file).value_or(std::string());
  fs::remove(list_file, error);
  const auto finish = [&](const std::string &reason) {
    *why = reason;
    std::error_code ignored;
    fs::remove_all(staging, ignored);
    return false;
  };
  const std::string holds = cfg_version(cfg).value_or(std::string());
  if (holds != tag) {
    return finish("the release branch holds " + (holds.empty() ? "no version" : holds) + ", not " +
                  tag + " yet");
  }
  const std::vector<ReleaseFile> files =
      files_for_platform(parse_whitelist(list), options_.platform_dir);
  const std::string binary = options_.platform_dir + "/" + kPluginBinary;
  bool has_binary = false;
  for (const ReleaseFile &file : files) {
    has_binary = has_binary || file.path == binary;
  }
  if (!has_binary) {
    return finish("the release branch lists no " + binary);
  }

  // Only what differs is fetched: between two releases that is usually the
  // .xpl alone, and never the fonts or the speech runtime's libraries.
  std::vector<ReleaseFile> changed;
  std::vector<models::Transfer> transfers;
  for (const ReleaseFile &file : files) {
    const auto have = file_crc32(inside(root_, file.path));
    if (have.has_value() && *have == file.crc32) {
      continue;
    }
    changed.push_back(file);
    transfers.push_back(
        {options_.release_branch_url + url_path(file.path), inside(staging, file.path)});
  }
  if (!transfers.empty() && !fetcher_->fetch(transfers, work, cancel_, nullptr, why)) {
    fs::remove_all(staging, error);
    return false;
  }
  if (cancel_.load()) {
    return finish("cancelled");
  }
  // Every file is proved before the first one is moved.
  std::vector<std::string> paths;
  for (const ReleaseFile &file : changed) {
    const auto got = file_crc32(inside(staging, file.path));
    if (!got.has_value() || *got != file.crc32) {
      return finish(file.path + " did not arrive as the release lists it");
    }
    paths.push_back(file.path);
  }
  // The config says which version is installed, to Skunkcrafts Updater too.
  paths.emplace_back(kCfgName);

  std::vector<std::string> replaced;
  if (!move_into_place(root_, staging, paths, &replaced, why)) {
    fs::remove_all(staging, error);
    return false;
  }
  fs::remove_all(staging, error);
  std::string record = "from|" + running_ + "\nto|" + tag + "\n";
  for (const std::string &path : replaced) {
    record += "replaced|" + path + "\n";
  }
  // Without the record the next start says nothing and leaves the files
  // moved aside where they are; the install itself stands.
  spit(work / kRecordName, record);
  return true;
}

} // namespace zoal_atc::update
