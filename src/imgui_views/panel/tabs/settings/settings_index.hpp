#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_INDEX_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_INDEX_HPP

#include "panel/canvas.hpp"
#include "panel/tabs/settings/flow.hpp"

#include <string>
#include <vector>

// Every setting the tab offers, in the order the sidebar lists them, and the
// search over them.
//
// One table rather than one function per section: the search needs every
// setting's words in one place to scan, and the sidebar needs the section list
// without drawing any of it.

namespace zoal_atc::ui::panel {

// One setting. `draw` lays out its own row or rows and leaves Flow advanced.
struct Setting {
  // Stable, and an ImGui id prefix: what a press is remembered by.
  const char *id;
  // English. What the row is called, and what the search matches.
  const char *title;
  // English words, space separated. Searched, never drawn: a pilot looks for
  // "whisper", not for "Speech recognition".
  const char *keywords;
  // English. Drawn under the row, and searched.
  const char *help;
  void (*draw)(Flow &, PanelSession &, PanelViewState &);
};

// A section of the sidebar, and the settings under it.
struct Section {
  const char *title;
  std::vector<Setting> settings;
};

// The sections, in sidebar order.
const std::vector<Section> &settings_sections();

// Whether `setting` matches `query`. Case and accent insensitive, over the
// title, the keywords, the help and the section's own title, each in English
// and in the language the panel is drawn in. An empty query matches everything.
bool setting_matches(const Setting &setting, const Section &section,
                     const std::string &query);

// Whether any setting of `section` matches `query`: what dims a sidebar entry
// when nothing under it is what the pilot typed.
bool section_matches(const Section &section, const std::string &query);

// The theme cards, which are the one setting too wide for a right-aligned
// control and so is drawn as its own file.
void draw_theme(Flow &flow, PanelSession &session, PanelViewState &state);

} // namespace zoal_atc::ui::panel

#endif