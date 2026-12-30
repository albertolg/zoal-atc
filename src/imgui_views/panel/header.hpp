#ifndef ZOAL_ATC_UI_PANEL_HEADER_HPP
#define ZOAL_ATC_UI_PANEL_HEADER_HPP

#include "panel/widgets.hpp"

// Everything the panel draws above the tab's content: the mast over it, the
// tabs under it, and the stale banner between.

namespace zoal_atc::ui::panel {

constexpr float kMastHeight = 44.0f;
constexpr float kTabsHeight = 36.0f;

// The console's verdict, at the mast's right: reachable, or why not.
void status_chip(const Canvas &canvas, ImVec2 max_right, bool ready, const std::string &value,
                 float *out_left);

// What there is to say about the plugin's own updates, ending at `max_right`
// (left of the console's verdict): a new version is out, is on its way, is
// waiting for a restart, or has just been installed. Pointing at it says what
// that means. Draws nothing, and leaves `out_left` at the edge it was given,
// when there is nothing to say.
void update_chip(const Canvas &canvas, ImVec2 max_right, const update::UpdateNotice &notice,
                 float *out_left);

// The round handle the HUD uses, so the two read as one instrument.
bool round_button(const Canvas &canvas, const char *id, ImVec2 centre, float diameter, Icon which,
                  ImU32 colour);

// The mast: the close handle, the console's verdict, and the panel's name.
void mast(const Canvas &canvas, PanelSession &session, ImVec2 min, float width,
          PanelViewResult &result);

// The tabs: a segmented control over the four of them.
void tabs(const Canvas &canvas, PanelViewState &state, ImVec2 min);

// The stale banner: a caution annunciator. Its height is known before it is
// drawn, so the content below can be placed under it.
float banner_height();
void banner(const Canvas &canvas, ImVec2 min, float width, const std::string &message);

} // namespace zoal_atc::ui::panel

#endif