#ifndef ZOAL_ATC_XPLANE_PLUGIN_TYPEFACE_HPP
#define ZOAL_ATC_XPLANE_PLUGIN_TYPEFACE_HPP

#include "../imgui_views/kit.hpp"

#include <functional>
#include <string>

namespace zoal_atc::xplane {

// The face the panel, the HUD and the traffic labels are set in, loaded into
// the current ImGui context: Inter, shipped in the plugin's fonts/ folder;
// without it X-Plane's own UI face, Roboto, which every install has. `log`
// is told which was used.
ui::Typeface load_plugin_typeface(const std::function<void(const std::string &)> &log);

} // namespace zoal_atc::xplane

#endif
