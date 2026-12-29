#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_ROWS_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_ROWS_HPP

#include "panel/tabs/settings/flow.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// The rows a setting is drawn as.
//
// A row is one line of label with its control against the right edge, and the
// help wrapped underneath it. Every builder ends its own row -- the divider and
// the gap to the next one included -- so a section is a list of calls and
// Flow keeps advancing on its own.
//
// The control is placed against the row's right edge rather than after the
// label: the control column then runs straight down a section, and a long label
// shortens itself instead of shoving the control around.

namespace zoal_atc::ui::panel {

// On or off. `set` runs after the frame, like every other press.
void toggle_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, bool on, bool enabled,
                const std::function<void(bool)> &set);

// One of `labels`, as a segmented chooser. `pick` is given the index chosen.
void choice_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, const std::vector<std::string> &labels,
                int selected, bool enabled, const std::function<void(int)> &pick);

// A number nudged by two buttons. `step` is given -1 for fewer and +1 for
// more, and works out the next value: the steps are not uniform (the logbook's
// grow by one, then five, then stop at "All"), and that is the caller's rule.
void stepper_row(Flow &flow, const char *id, const std::string &label,
                 const std::string &help, const std::string &value,
                 bool can_fewer, bool can_more, const std::function<void(int)> &step);

// A label, an entry field and the buttons that act on it. Returns whether Enter
// was pressed in the field.
bool text_row(Flow &flow, const char *id, const std::string &label,
              const std::string &help, char *buffer, std::size_t capacity,
              const FieldOptions &options, std::vector<RowButton> buttons);

// A value the pilot reads and cannot change, such as the console's address.
void readout_row(Flow &flow, const std::string &label, const std::string &help,
                 const std::string &value);

// A label and one button, for a row that does something rather than chooses.
void action_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, const std::string &button_label,
                Variant variant, bool enabled, const std::function<void()> &press);

// The error a save left behind, under the row that raised it.
void row_error(Flow &flow, const std::string &error);

} // namespace zoal_atc::ui::panel

#endif