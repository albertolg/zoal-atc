#ifndef ZOAL_ATC_XPLANE_PLUGIN_UPDATE_HPP
#define ZOAL_ATC_XPLANE_PLUGIN_UPDATE_HPP

#include <string>

// The plugin's own updates: GitHub is asked for the latest release when the
// plugin starts and every six hours, the panel's mast says when one is out,
// and with auto_update on it is installed for the next start
// (zoal_atc/update/updater.hpp).
namespace zoal_atc::xplane::plugin {

// auto_update in zoal_atc.cfg: whether a newer release is installed, or only
// announced. Off until the pilot turns it on.
extern bool g_auto_update;

// Startup, once the config is read: reports what the last session installed
// and starts the checks. `version` is this build's.
void start_update(const std::string &plugin_root, const std::string &version);
// The panel's switch, already saved.
void set_auto_update(bool on);
// Each flight loop: logs what the updater did and tells the panel.
void service_update();
// Stops a download in progress and joins the thread.
void stop_update();

} // namespace zoal_atc::xplane::plugin

#endif
