#ifndef ZOAL_ATC_UPDATE_UPDATER_HPP
#define ZOAL_ATC_UPDATE_UPDATER_HPP

#include "zoal_atc/models/fetcher.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace zoal_atc::update {

// Where the plugin stands against the latest release.
struct UpdateStatus {
  enum class State {
    unknown,     // not asked yet, or GitHub did not answer
    current,     // nothing newer is out
    available,   // `latest` is out and is not installed
    downloading, // `latest` is being fetched
    installed,   // `latest` is in the plugin folder, for the next start
  };
  State state = State::unknown;
  std::string latest; // the tag, "v1.10.0"; empty until one is known
};

// What an earlier session installed and this one is the first to run.
struct InstalledUpdate {
  std::string from; // the version that installed it, as that build wrote it
  std::string to;   // the tag it installed
};

// What the panel's mast says about updates, if anything.
struct UpdateNotice {
  enum class Kind { none, available, downloading, restart, updated };
  Kind kind = Kind::none;
  std::string version; // the tag the notice is about
};

// An update just installed outranks one just run: the pilot is told to
// restart for the newer one rather than that they are on the older.
UpdateNotice notice_for(const UpdateStatus &status, const std::optional<InstalledUpdate> &updated);

// Run once at startup, before an Updater: clears away what the last install
// left behind (the replaced files it could not delete while they were loaded,
// and its record), and returns that install when this build is the version it
// installed. `messages` gets what is worth logging.
std::optional<InstalledUpdate> finish_installed_update(const std::filesystem::path &plugin_root,
                                                       std::string_view running_version,
                                                       std::vector<std::string> *messages);

// Updater asks GitHub which release is the latest, when it starts and every
// `interval` after, off the main thread. With auto-install on, a newer one is
// fetched from the release branch (only the files that differ, each checked
// against the branch's CRC-32 list before anything is touched) and moved into
// the plugin folder. A file in use is renamed aside rather than overwritten,
// so the running plugin is not disturbed and X-Plane loads the new one at its
// next start.
//
// It never installs over a build that is not a tagged release, never installs
// anything but the latest release, and never an older one. The models are not
// its business: the new plugin fetches whichever it pins when it starts.
class Updater {
public:
  struct Options {
    std::string latest_release_url = "https://api.github.com/repos/x-z7a/zoal-atc/releases/latest";
    // Ends in a slash; the files' paths are appended to it.
    std::string release_branch_url =
        "https://raw.githubusercontent.com/x-z7a/zoal-atc/refs/heads/release/release/";
    std::chrono::milliseconds interval{std::chrono::hours(6)};
    std::string platform_dir; // empty is this build's
  };

  Updater(std::filesystem::path plugin_root, std::string running_version,
          std::unique_ptr<models::Fetcher> fetcher, Options options);
  Updater(std::filesystem::path plugin_root, std::string running_version,
          std::unique_ptr<models::Fetcher> fetcher);
  ~Updater(); // cancels a download in progress and joins

  Updater(const Updater &) = delete;
  Updater &operator=(const Updater &) = delete;

  // Starts the thread: a check now, then one every interval.
  void start();
  // One check, and an install if one is due, on the caller's thread. What
  // the thread does each time; here for tests.
  void run_once();

  // Whether a newer release is installed or only announced. Turning it on
  // with one already announced installs it now.
  void set_auto_install(bool on);

  UpdateStatus status() const;
  // What happened, for the main thread to log.
  std::vector<std::string> take_messages();

private:
  void run();
  void check();
  void install_if_due();
  bool install(const std::string &tag, std::string *why);
  void set(UpdateStatus::State state, const std::string &latest);
  void say(std::string message);

  std::filesystem::path root_;
  std::string running_;
  std::unique_ptr<models::Fetcher> fetcher_;
  Options options_;

  mutable std::mutex mutex_;
  std::condition_variable wake_;
  UpdateStatus status_;
  std::vector<std::string> messages_;
  bool woken_ = false;
  // A build that is not a tagged release has said, once, that it is left alone.
  bool told_local_build_ = false;
  std::atomic_bool auto_install_{false};
  std::atomic_bool cancel_{false};
  std::thread thread_;
};

} // namespace zoal_atc::update

#endif // ZOAL_ATC_UPDATE_UPDATER_HPP
