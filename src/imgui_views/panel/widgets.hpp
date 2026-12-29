#ifndef ZOAL_ATC_UI_PANEL_WIDGETS_HPP
#define ZOAL_ATC_UI_PANEL_WIDGETS_HPP

#include "panel/canvas.hpp"

#include <cstddef>
#include <string>
#include <vector>

// The panel's controls: a Materialize button, a sunken field, wrapped prose, a
// segmented chooser and the card its figures stand on.
//
// None of them is ImGui's own chrome: the panel is a window inside a sim, and
// ImGui's would give it away.

namespace zoal_atc::ui::panel {

// --- controls -----------------------------------------------------------------------

enum class Variant { filled, tonal, outlined, text, warn };

float button_width(const Canvas &canvas, const std::string &label, float px = 14.0f,
                   float pad = 16.0f);

// A Materialize button: a pill, a state layer when hovered, the M3 disabled
// treatment when it cannot be pressed. Returns whether it was pressed.
bool button(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size,
            const std::string &label, Variant variant, bool enabled = true,
            float px = 14.0f);

struct FieldOptions {
  const char *hint = "";
  bool password = false;
  bool readout = false; // a frequency: tabular, in the accent
  bool enabled = true;
};

// A sunken pill entry field, the FMS scratchpad look. Returns true when Enter
// was pressed in it.
bool field(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size, char *buffer,
           std::size_t capacity, const FieldOptions &options);

// A buffer's contents without the spaces around them: what a press sends.
std::string trimmed(const char *buffer);

void set_buffer(char *buffer, std::size_t capacity, const std::string &value);

// Wrapped prose, held to a reading measure. Returns its height.
float paragraph(const Canvas &canvas, ImVec2 pos, float width, const std::string &value,
                ImU32 colour, float px = 14.0f, float line_height = 1.5f);

float paragraph_height(const Canvas &canvas, float width, const std::string &value,
                       float px = 14.0f, float line_height = 1.5f);

// The card every tab stands its figures on.
void card(const Canvas &canvas, ImVec2 min, ImVec2 max);

// How wide a segmented chooser of these labels is, which is what the row above
// needs to know before it can place anything beside one.
float segmented_width(const Canvas &canvas, const std::vector<std::string> &labels);

// A segmented chooser starting at `left`. Returns which is chosen.
//
// `enabled` false draws it in Material's disabled treatment and reports no
// change, the way button() does: a setting the plugin has not answered yet is
// not something to press.
int segmented_at(const Canvas &canvas, const char *id, float left, float y,
                 const std::vector<std::string> &labels, int selected,
                 float *out_width, bool enabled = true);

// A segmented chooser, the tabs' look at a smaller size, ending at `right`.
// Returns which is chosen.
int segmented(const Canvas &canvas, const char *id, float right, float y,
              const std::vector<std::string> &labels, int selected,
              float *out_width, bool enabled = true);

} // namespace zoal_atc::ui::panel

#endif
