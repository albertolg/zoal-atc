#ifndef ZOAL_ATC_UI_PANEL_CHROME_HPP
#define ZOAL_ATC_UI_PANEL_CHROME_HPP

#include "panel/widgets.hpp"
#include "zoal_atc/gui/traffic_label.hpp"

// The panel's frame: the mast over it, the tabs under it, the stale banner
// between, and the one control both the Traffic tab and Settings offer.

namespace zoal_atc::ui::panel {

constexpr float kMastHeight = 44.0f;
constexpr float kTabsHeight = 36.0f;

// The console's verdict, at the mast's right: reachable, or why not.
void status_chip(const Ui &ui, ImVec2 max_right, bool ready,
                 const std::string &value, float *out_left);

// The round handle the HUD uses, so the two read as one instrument.
bool round_button(const Ui &ui, const char *id, ImVec2 centre, float diameter,
                  Icon which, ImU32 colour);

// The mast: the close handle, the console's verdict, and the panel's name.
void mast(const Ui &ui, PanelSession &session, ImVec2 min, float width,
          PanelViewResult &result);

// The tabs: a segmented control over the four of them.
void tabs(const Ui &ui, PanelViewState &state, ImVec2 min);

// The stale banner: a caution annunciator. Its height is known before it is
// drawn, so the content below can be placed under it.
float banner_height();
void banner(const Ui &ui, ImVec2 min, float width, const std::string &message);

// When the tags over the aircraft are drawn, as the Traffic tab and Settings
// both offer it. Returns the width taken, so a row can place beside it.
float label_mode_picker(const Ui &ui, PanelSession &session, float left,
                        float y, bool ready);

} // namespace zoal_atc::ui::panel

#endif
