#include "test_support.hpp"
#include "zoal_atc/update/release_files.hpp"
#include "zoal_atc/update/updater.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using test::require;

namespace {

namespace fs = std::filesystem;
using namespace zoal_atc::update;
using State = UpdateStatus::State;

const std::string kLatest = "https://api/latest";
const std::string kBranch = "https://raw/release/";

void write(const fs::path &path, const std::string &bytes) {
  fs::create_directories(path.parent_path());
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << bytes;
}

std::string slurp(const fs::path &path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), {});
}

// GitHub, as far as the updater can tell: what each URL serves, and every URL
// it was asked for.
class FakeFetcher final : public zoal_atc::models::Fetcher {
public:
  std::map<std::string, std::string> served;
  std::vector<std::string> asked;

  bool fetch(const std::vector<zoal_atc::models::Transfer> &transfers, const fs::path &,
             const std::atomic_bool &, const std::function<void()> &, std::string *why) override {
    bool ok = true;
    for (const auto &transfer : transfers) {
      asked.push_back(transfer.url);
      const auto found = served.find(transfer.url);
      if (found == served.end()) {
        *why = "404 " + transfer.url;
        ok = false;
        continue;
      }
      write(transfer.destination, found->second);
    }
    return ok;
  }

  bool was_asked(const std::string &url) const {
    for (const std::string &one : asked) {
      if (one == url) {
        return true;
      }
    }
    return false;
  }
};

// An installed v1.9.0 on a Mac, and a release branch holding `tag`: a new
// .xpl, the same font, a README that is new to the install, and the other
// platforms' files, which are none of this install's business.
struct Fixture {
  fs::path root;
  FakeFetcher *github = nullptr;
  std::unique_ptr<Updater> updater;
};

std::string release_json(const std::string &tag) {
  return R"({"url":"u","author":{"login":"someone","tag_name":"inner"},"tag_name":")" + tag +
         R"(","draft":false})";
}

std::string line(const std::string &path, const std::string &bytes) {
  return path + "|" + std::to_string(crc32_of(bytes)) + "\n";
}

Fixture fixture(const std::string &name, const std::string &running, const std::string &tag) {
  Fixture f;
  f.root = fs::temp_directory_path() / ("zoal-atc-updater-" + name);
  fs::remove_all(f.root);
  write(f.root / "mac_x64" / "zoal-atc.xpl", "old plugin");
  write(f.root / "fonts" / "Inter-Bold.ttf", "a font");
  write(f.root / "skunkcrafts_updater.cfg", "version|v1.9.0\n");
  write(f.root / "logbook" / "flights.csv", "the pilot's own");

  auto github = std::make_unique<FakeFetcher>();
  f.github = github.get();
  github->served[kLatest] = release_json(tag);
  github->served[kBranch + "skunkcrafts_updater.cfg"] = "zone|custom\nversion|" + tag + "\n";
  github->served[kBranch + "skunkcrafts_updater_whitelist.txt"] =
      line("README.txt", "read me") + line("fonts/Inter-Bold.ttf", "a font") +
      line("mac_x64/zoal-atc.xpl", "new plugin") + line("win_x64/zoal-atc.xpl", "windows plugin") +
      line(tag, tag + "\n");
  github->served[kBranch + "README.txt"] = "read me";
  github->served[kBranch + "fonts/Inter-Bold.ttf"] = "a font";
  github->served[kBranch + "mac_x64/zoal-atc.xpl"] = "new plugin";
  github->served[kBranch + "win_x64/zoal-atc.xpl"] = "windows plugin";

  Updater::Options options;
  options.latest_release_url = kLatest;
  options.release_branch_url = kBranch;
  options.platform_dir = "mac_x64";
  f.updater = std::make_unique<Updater>(f.root, running, std::move(github), options);
  return f;
}

bool logged(Updater &updater, const std::string &words) {
  for (const std::string &message : updater.take_messages()) {
    if (message.find(words) != std::string::npos) {
      return true;
    }
  }
  return false;
}

// The label: a newer release is announced and nothing is downloaded until the
// pilot asks for that.
void test_announces_without_installing() {
  Fixture f = fixture("announce", "1.9.0", "v1.10.0");
  require(f.updater->status().state == State::unknown, "nothing is known before a check");
  f.updater->run_once();
  const UpdateStatus status = f.updater->status();
  require(status.state == State::available, "a newer release is available");
  require(status.latest == "v1.10.0", "and it is named");
  require(f.github->asked.size() == 1, "only the release was asked for");
  require(slurp(f.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "the plugin is untouched");
  require(!fs::exists(f.root / "update" / "latest.json"), "the answer is not left on disk");
  require(logged(*f.updater, "v1.10.0 is out"), "the log says so");
  // Said once, not every six hours.
  f.updater->run_once();
  require(!logged(*f.updater, "is out"), "a second check does not repeat it");
}

void test_current_and_older_releases() {
  Fixture same = fixture("same", "1.10.0", "v1.10.0");
  same.updater->set_auto_install(true);
  same.updater->run_once();
  require(same.updater->status().state == State::current, "the latest release is current");

  // A build made after the latest tag is ahead of it, not behind.
  Fixture ahead = fixture("ahead", "1.10.0-4-gabc1234", "v1.10.0");
  ahead.updater->run_once();
  require(ahead.updater->status().state == State::current, "a build past the tag is current");

  Fixture newer = fixture("newer", "2.0.0", "v1.10.0");
  newer.updater->set_auto_install(true);
  newer.updater->run_once();
  require(newer.updater->status().state == State::current, "an older release is never offered");
  require(newer.github->asked.size() == 1, "nor fetched");

  Fixture dev = fixture("dev", "dev", "v1.10.0");
  dev.updater->run_once();
  require(dev.updater->status().state == State::current, "a build with no version is not nagged");
}

void test_no_answer_keeps_what_was_known() {
  Fixture f = fixture("offline", "1.9.0", "v1.10.0");
  f.updater->run_once();
  f.github->served.erase(kLatest);
  f.updater->run_once();
  require(f.updater->status().state == State::available, "an offline check forgets nothing");
  require(logged(*f.updater, "could not ask GitHub"), "and says it could not ask");

  Fixture junk = fixture("junk", "1.9.0", "v1.10.0");
  junk.github->served[kLatest] = "<html>rate limited</html>";
  junk.updater->run_once();
  require(junk.updater->status().state == State::unknown, "an answer that is no release is none");
}

// The install: only what differs is fetched, each file is the release's, the
// old ones are gone, and nothing outside the release's list is touched.
void test_installs_what_changed() {
  Fixture f = fixture("install", "1.9.0", "v1.10.0");
  f.updater->set_auto_install(true);
  f.updater->run_once();
  require(f.updater->status().state == State::installed, "the release is installed");
  require(slurp(f.root / "mac_x64" / "zoal-atc.xpl") == "new plugin", "the plugin is the new one");
  require(slurp(f.root / "README.txt") == "read me", "a file new to the install arrives");
  require(slurp(f.root / "skunkcrafts_updater.cfg").find("version|v1.10.0") != std::string::npos,
          "the config names the new version");
  require(!f.github->was_asked(kBranch + "fonts/Inter-Bold.ttf"),
          "an unchanged file is not fetched");
  require(!f.github->was_asked(kBranch + "win_x64/zoal-atc.xpl"), "nor another platform's");
  require(!fs::exists(f.root / "win_x64"), "which is not installed either");
  require(!fs::exists(f.root / "v1.10.0"), "nor the branch's marker file");
  require(slurp(f.root / "logbook" / "flights.csv") == "the pilot's own",
          "the logbook is left alone");
  require(!fs::exists(f.root / "mac_x64" / "zoal-atc.xpl.old"), "the old plugin is cleared away");
  require(!fs::exists(f.root / "update" / "staging"), "and so is the download");
  require(logged(*f.updater, "the next time it starts"), "the log says when it takes effect");

  // Once is enough: another check does not fetch it again.
  const std::size_t asked = f.github->asked.size();
  f.updater->run_once();
  require(f.updater->status().state == State::installed, "it stays installed");
  require(f.github->asked.size() == asked + 1, "only the release is asked for again");

  // The next start, on the new build, is told what happened, once.
  std::vector<std::string> messages;
  const auto updated = finish_installed_update(f.root, "1.10.0", &messages);
  require(updated.has_value(), "the new build learns it was just installed");
  require(updated->from == "1.9.0" && updated->to == "v1.10.0", "from what, to what");
  require(messages.size() == 1, "and logs it");
  require(!finish_installed_update(f.root, "1.10.0", &messages).has_value(), "only the first time");
}

void test_switching_on_installs_what_was_announced() {
  Fixture f = fixture("switch", "1.9.0", "v1.10.0");
  f.updater->start();
  for (int i = 0; i < 500 && f.updater->status().state != State::available; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  require(f.updater->status().state == State::available, "the thread's first check announces it");
  f.updater->set_auto_install(true);
  for (int i = 0; i < 500 && f.updater->status().state != State::installed; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  require(f.updater->status().state == State::installed, "switching it on installs it at once");
  f.updater.reset(); // joins
}

void test_refuses_what_it_cannot_prove() {
  // A local build is the developer's; a release is not put over it.
  Fixture local = fixture("local", "1.9.0-2-gabc1234", "v1.10.0");
  local.updater->set_auto_install(true);
  local.updater->run_once();
  require(local.updater->status().state == State::available, "a local build is only told");
  require(slurp(local.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "and is left alone");
  require(logged(*local.updater, "local build"), "with the reason logged");

  // The branch is pushed after the release is published: until it is, wait.
  Fixture behind = fixture("behind", "1.9.0", "v1.10.0");
  behind.github->served[kBranch + "skunkcrafts_updater.cfg"] = "version|v1.9.0\n";
  behind.updater->set_auto_install(true);
  behind.updater->run_once();
  require(behind.updater->status().state == State::available, "a branch still behind is not used");
  require(slurp(behind.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "nothing is replaced");
  require(logged(*behind.updater, "not v1.10.0 yet"), "and the log says why");

  // A file that is not the bytes the list names stops everything.
  Fixture corrupt = fixture("corrupt", "1.9.0", "v1.10.0");
  corrupt.github->served[kBranch + "mac_x64/zoal-atc.xpl"] = "new plug";
  corrupt.updater->set_auto_install(true);
  corrupt.updater->run_once();
  require(corrupt.updater->status().state == State::available, "a bad download installs nothing");
  require(slurp(corrupt.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "the plugin stays");
  require(!fs::exists(corrupt.root / "README.txt"), "and so does every other file");
  require(!fs::exists(corrupt.root / "update" / "staging"), "the download is thrown away");

  // A file that will not download is the same.
  Fixture missing = fixture("missing", "1.9.0", "v1.10.0");
  missing.github->served.erase(kBranch + "README.txt");
  missing.updater->set_auto_install(true);
  missing.updater->run_once();
  require(missing.updater->status().state == State::available, "a missing file installs nothing");
  require(slurp(missing.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "the plugin stays");

  // A list that would write outside the plugin folder has that line dropped,
  // and one with no plugin for this platform is no release at all.
  Fixture hostile = fixture("hostile", "1.9.0", "v1.10.0");
  hostile.github->served[kBranch + "skunkcrafts_updater_whitelist.txt"] =
      line("../escaped.txt", "x") + line("README.txt", "read me");
  hostile.updater->set_auto_install(true);
  hostile.updater->run_once();
  require(hostile.updater->status().state == State::available, "a list with no plugin is refused");
  require(!fs::exists(hostile.root.parent_path() / "escaped.txt"), "nothing is written outside");
}

// A part-way failure puts back what was already moved: a new plugin beside an
// old runtime is worse than either.
void test_a_failed_move_is_undone() {
  Fixture f = fixture("undo", "1.9.0", "v1.10.0");
  // README.txt is listed before the plugin; a folder of that name in the way
  // of mac_x64/zoal-atc.xpl's aside name stops the second move.
  fs::create_directories(f.root / "mac_x64" / "zoal-atc.xpl.old" / "in-the-way");
  f.updater->set_auto_install(true);
  f.updater->run_once();
  require(f.updater->status().state == State::available, "the install is refused");
  require(slurp(f.root / "mac_x64" / "zoal-atc.xpl") == "old plugin", "the plugin is the old one");
  require(!fs::exists(f.root / "README.txt"), "and the file moved before it is taken back");
  require(slurp(f.root / "skunkcrafts_updater.cfg") == "version|v1.9.0\n", "the config too");
}

void test_the_next_start() {
  const fs::path root = fs::temp_directory_path() / "zoal-atc-updater-next-start";
  fs::remove_all(root);
  std::vector<std::string> messages;
  require(!finish_installed_update(root, "1.10.0", &messages).has_value(), "no record, no news");
  require(messages.empty(), "and nothing to log");

  // Windows could not delete the loaded DLLs; the next start does.
  write(root / "win_x64" / "zoal-atc.xpl.old", "old");
  write(root / "outside.old", "not ours");
  write(root / "update" / "installed.txt",
        "from|1.9.0\r\nto|v1.10.0\r\nreplaced|win_x64/zoal-atc.xpl\r\nreplaced|../outside\r\n");
  const auto updated = finish_installed_update(root, "1.10.0", &messages);
  require(updated.has_value() && updated->to == "v1.10.0", "the install is reported");
  require(!fs::exists(root / "win_x64" / "zoal-atc.xpl.old"), "what was moved aside is cleared");
  require(fs::exists(root / "outside.old"), "a path out of the folder is not followed");
  require(!fs::exists(root / "update" / "installed.txt"), "the record is read once");

  // An install that did not take (the old .xpl loaded again) is not announced.
  write(root / "update" / "installed.txt", "from|1.9.0\nto|v1.10.0\n");
  messages.clear();
  require(!finish_installed_update(root, "1.9.0", &messages).has_value(), "the old build says no");
  require(messages.size() == 1, "but logs the mismatch");
}

void test_notice() {
  const InstalledUpdate updated{"1.9.0", "v1.10.0"};
  require(notice_for({State::unknown, ""}, std::nullopt).kind == UpdateNotice::Kind::none,
          "nothing known, nothing said");
  require(notice_for({State::current, "v1.10.0"}, std::nullopt).kind == UpdateNotice::Kind::none,
          "current says nothing");
  const UpdateNotice available = notice_for({State::available, "v1.11.0"}, updated);
  require(available.kind == UpdateNotice::Kind::available && available.version == "v1.11.0",
          "a newer release outranks having just updated");
  require(notice_for({State::downloading, "v1.11.0"}, std::nullopt).kind ==
              UpdateNotice::Kind::downloading,
          "downloading");
  require(notice_for({State::installed, "v1.11.0"}, std::nullopt).kind ==
              UpdateNotice::Kind::restart,
          "installed asks for a restart");
  const UpdateNotice fresh = notice_for({State::current, "v1.10.0"}, updated);
  require(fresh.kind == UpdateNotice::Kind::updated && fresh.version == "v1.10.0",
          "the first start on a new version says so");
}

} // namespace

int main() {
  test_announces_without_installing();
  test_current_and_older_releases();
  test_no_answer_keeps_what_was_known();
  test_installs_what_changed();
  test_switching_on_installs_what_was_announced();
  test_refuses_what_it_cannot_prove();
  test_a_failed_move_is_undone();
  test_the_next_start();
  test_notice();
  return test::result();
}
