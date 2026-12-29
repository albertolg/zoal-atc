#include "panel/canvas.hpp"
#include "panel/tabs/settings/settings_rows.hpp"
#include "panel/theme.hpp"

#include <algorithm>

// The rows a setting is drawn as: a label on the left, its control against the
// right edge of the same line, and the help wrapped underneath.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

namespace {

// A row's frame. `label_max` starts as the label's own width and each builder
// narrows it to whatever its control leaves, so a long label shortens itself
// rather than running under the control.
struct Band {
  Flow &flow;
  std::string label;
  float left;
  float right;
  float top;
  float label_max;
};

// The space above a row, between the control and its help, and below the help.
constexpr float kAbove = 10.0f;
constexpr float kBelow = 10.0f;
constexpr float kToHelp = 6.0f;

// Tracked text has no ellipsis of its own, and a label running under its
// control is worse than a short one.
std::string clipped_label(const Canvas &canvas, const std::string &value,
                          float width) {
  const std::string upper_value = upper(value);
  if (label_width(canvas, upper_value) <= width) {
    return upper_value;
  }
  std::string cut = upper_value;
  while (!cut.empty() && label_width(canvas, cut + "...") > width) {
    cut.pop_back();
  }
  return cut + "...";
}

Band begin_band(Flow &flow, const std::string &label) {
  flow.y += kAbove;
  return Band{flow, label, flow.x + 2.0f, flow.x + flow.width - 2.0f, flow.y,
              label_width(flow.canvas, label)};
}

// The label, the help under it, and the rule that closes the row.
void end_band(const Band &band, float height, const std::string &help) {
  const Canvas &canvas = band.flow.canvas;
  const Palette &p = canvas.p;
  label_text(canvas, ImVec2(band.left, centred(band.top, height, canvas.css(11.0f))),
             clipped_label(canvas, band.label, band.label_max), p.text_dim);
  band.flow.y = band.top + height;
  if (!help.empty()) {
    band.flow.y += kToHelp;
    // Held to a reading measure: a 1400px line is read once and lost on the
    // way back.
    band.flow.y += paragraph(canvas, ImVec2(band.left, band.flow.y),
                             std::min(band.right - band.left, 680.0f), help,
                             p.text_dim);
  }
  band.flow.y += kBelow;
  if (!band.flow.last) {
    canvas.draw->AddLine(ImVec2(band.left, band.flow.y),
                         ImVec2(band.right, band.flow.y), p.border, 1.0f);
    band.flow.y += 1.0f;
  }
}

} // namespace

void toggle_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, bool on, bool enabled,
                const std::function<void(bool)> &set) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  // Sized to the wider of the two so the button does not change width when it
  // is flipped.
  const float width =
      std::max(button_width(canvas, tr("On")), button_width(canvas, tr("Off"))) + 12.0f;
  const float x = band.right - width;
  band.label_max = x - band.left - 12.0f;
  if (button(canvas, id, ImVec2(x, band.top), ImVec2(width, kButtonHeight),
             on ? tr("On") : tr("Off"), on ? Variant::filled : Variant::outlined,
             enabled)) {
    const bool next = !on;
    canvas.later([set, next] { set(next); });
  }
  end_band(band, kButtonHeight, help);
}

void choice_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, const std::vector<std::string> &labels,
                int selected, bool enabled, const std::function<void(int)> &pick) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  const float width = segmented_width(canvas, labels);
  const float x = band.right - width;
  band.label_max = x - band.left - 12.0f;
  // The chooser is 28px to a button's 34: centred on the same line.
  const int chosen = segmented(canvas, id, band.right, band.top + 3.0f, labels,
                               selected, nullptr, enabled);
  if (chosen != selected) {
    canvas.later([pick, chosen] { pick(chosen); });
  }
  end_band(band, kButtonHeight, help);
}

void stepper_row(Flow &flow, const char *id, const std::string &label,
                 const std::string &help, const std::string &value, bool can_fewer,
                 bool can_more, const std::function<void(int)> &step) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  const std::string minus = "\xE2\x88\x92"; // a minus sign
  const float mw = button_width(canvas, minus) + 8.0f;
  const float pw = button_width(canvas, "+") + 8.0f;
  const float vw = measure(canvas.face.semibold, canvas.css(15.0f), value).x + 24.0f;
  const float x = band.right - (mw + vw + pw);
  band.label_max = x - band.left - 12.0f;

  if (button(canvas, (std::string(id) + "-fewer").c_str(), ImVec2(x, band.top),
             ImVec2(mw, kButtonHeight), minus, Variant::outlined, can_fewer)) {
    canvas.later([step] { step(-1); });
  }
  const float value_x = x + mw;
  const float value_px = canvas.css(15.0f);
  const ImVec2 shown = measure(canvas.face.semibold, value_px, value);
  canvas.draw->AddText(canvas.face.semibold, value_px,
                       ImVec2(value_x + (vw - shown.x) * 0.5f,
                              centred(band.top, kButtonHeight, value_px)),
                       canvas.p.text, value.c_str());
  if (button(canvas, (std::string(id) + "-more").c_str(),
             ImVec2(value_x + vw, band.top), ImVec2(pw, kButtonHeight), "+",
             Variant::outlined, can_more)) {
    canvas.later([step] { step(1); });
  }
  end_band(band, kButtonHeight, help);
}

bool text_row(Flow &flow, const char *id, const std::string &label,
              const std::string &help, char *buffer, std::size_t capacity,
              const FieldOptions &options, std::vector<RowButton> buttons) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  // The label keeps a column of its own so the fields down a section line up.
  const float label_w = 150.0f;
  band.label_max = label_w - 12.0f;
  float buttons_w = 0.0f;
  for (const RowButton &b : buttons) {
    buttons_w += button_width(canvas, b.label) + 8.0f;
  }
  const float field_x = band.left + label_w;
  const float field_w =
      std::max(120.0f, band.right - field_x - (buttons.empty() ? 0.0f : buttons_w));
  const bool entered = field(canvas, id, ImVec2(field_x, band.top),
                             ImVec2(field_w, kInputHeight), buffer, capacity, options);
  float bx = field_x + field_w + 8.0f;
  for (const RowButton &b : buttons) {
    const float bw = button_width(canvas, b.label);
    if (button(canvas, b.label.c_str(), ImVec2(bx, band.top + 1.0f),
               ImVec2(bw, kButtonHeight), b.label, b.variant, b.enabled)) {
      *b.pressed = true;
    }
    bx += bw + 8.0f;
  }
  end_band(band, kInputHeight, help);
  return entered;
}

void readout_row(Flow &flow, const std::string &label, const std::string &help,
                 const std::string &value) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  const float px = canvas.css(15.0f);
  // Left aligned in what the label leaves rather than against the right edge:
  // an address reads as an address, and a long one still fits.
  const float column = std::max(150.0f, band.label_max + 12.0f);
  const float value_x = band.left + column;
  canvas.draw->AddText(canvas.face.semibold, px,
                       ImVec2(value_x, centred(band.top, kButtonHeight, px)),
                       canvas.p.text,
                       fit(canvas.face.semibold, px, value, band.right - value_x).c_str());
  band.label_max = column - 12.0f;
  end_band(band, kButtonHeight, help);
}

void action_row(Flow &flow, const char *id, const std::string &label,
                const std::string &help, const std::string &button_label,
                Variant variant, bool enabled, const std::function<void()> &press) {
  Band band = begin_band(flow, label);
  const Canvas &canvas = flow.canvas;
  const float width = button_width(canvas, button_label) + 12.0f;
  const float x = band.right - width;
  band.label_max = x - band.left - 12.0f;
  if (button(canvas, id, ImVec2(x, band.top), ImVec2(width, kButtonHeight),
             button_label, variant, enabled)) {
    canvas.later(press);
  }
  end_band(band, kButtonHeight, help);
}

void row_error(Flow &flow, const std::string &error) { flow.error(error); }

} // namespace zoal_atc::ui::panel