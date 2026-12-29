#ifndef ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_HPP
#define ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_HPP

#include "panel/theme.hpp"
#include "panel/canvas.hpp"

namespace zoal_atc::ui::panel {

// The Traffic tab: the aircraft this plugin draws for the console, nearest
// first: tap one to track it (its label turns cyan in the sim and it is pinned
// in the card above the list), and follow it to chase it with the outside
// camera.
void traffic_tab(const Canvas &canvas, PanelSession &session, PanelViewState &state,
                 ImVec2 min, ImVec2 max);

// Runs a TrafficActions callback after the frame, if there is one. An empty `id`
// clears: untrack, or stop following.
void run_track(const Canvas &canvas, const std::string &id);
void run_follow(const Canvas &canvas, const std::string &id);

// A person or the console's AI: the dot before every callsign. And whether the
// aircraft is climbing, descending or level.
ImU32 kind_colour(const Palette &p, bool pilot);
ImU32 trend_colour(const Palette &p, int trend);

} // namespace zoal_atc::ui::panel

#endif
