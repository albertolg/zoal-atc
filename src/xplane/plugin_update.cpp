#include "plugin_update.hpp"

#include "panel_window.hpp"
#include "plugin_runtime.hpp"
#include "zoal_atc/update/updater.hpp"

#include <memory>
#include <optional>
#include <vector>

namespace zoal_atc::xplane::plugin {

bool g_auto_update = false;

namespace {

std::unique_ptr<zoal_atc::update::Updater> g_updater;
// What the last session installed, when this is the first start on it.
std::optional<zoal_atc::update::InstalledUpdate> g_updated;
zoal_atc::update::UpdateNotice g_notice;

} // namespace

void start_update(const std::string &plugin_root, const std::string &version) {
  std::vector<std::string> messages;
  g_updated = zoal_atc::update::finish_installed_update(plugin_root, version, &messages);
  for (const std::string &message : messages) {
    log_line("update: " + message);
  }
  g_updater = std::make_unique<zoal_atc::update::Updater>(plugin_root, version,
                                                          zoal_atc::models::make_curl_fetcher());
  g_updater->set_auto_install(g_auto_update);
  g_updater->start();
  log_line(
      std::string("update: this is ") + version +
      "; the latest release is checked for now and every six hours, and " +
      (g_auto_update ? "installed for the next start" : "only announced (auto_update is off)"));
}

void set_auto_update(bool on) {
  g_auto_update = on;
  if (g_updater) {
    g_updater->set_auto_install(on);
  }
}

void service_update() {
  if (!g_updater) {
    return;
  }
  for (const std::string &message : g_updater->take_messages()) {
    log_line("update: " + message);
  }
  const auto notice = zoal_atc::update::notice_for(g_updater->status(), g_updated);
  if (notice.kind != g_notice.kind || notice.version != g_notice.version) {
    g_notice = notice;
    zoal_atc::xplane::panel_update_notice(notice);
  }
}

void stop_update() { g_updater.reset(); }

} // namespace zoal_atc::xplane::plugin
