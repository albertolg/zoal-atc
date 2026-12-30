#include "plugin_typeface.hpp"

#include "zoal_atc/gui/panel_paths.hpp"

#include <XPLMPlugin.h>
#include <XPLMUtilities.h>

#include <filesystem>

namespace zoal_atc::xplane {

ui::Typeface load_plugin_typeface(const std::function<void(const std::string &)> &log) {
  char binary[1024] = {};
  XPLMGetPluginInfo(XPLMGetMyID(), nullptr, binary, nullptr, nullptr);
  char system_path[1024] = {};
  XPLMGetSystemPath(system_path);
  return ui::load_typeface(std::filesystem::path(gui::plugin_root_from_binary_path(binary)) /
                               "fonts",
                           std::filesystem::path(system_path) / "Resources" / "fonts", log);
}

} // namespace zoal_atc::xplane
