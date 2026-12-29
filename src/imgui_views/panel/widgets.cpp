#include "panel/canvas.hpp"
#include "panel/widgets.hpp"
#include "imgui_internal.h"

#include <cstdio>

// The panel's controls: a button, a field, wrapped prose and a
// segmented chooser, plus the card every tab stands its figures on.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

float button_width(const Canvas &canvas, const std::string &label, float px,
                   float pad) {
  return measure(canvas.face.semibold, canvas.css(px), label).x + pad * 2.0f;
}

// A Materialize button: a pill, a state layer when hovered, the M3 disabled
// treatment when it cannot be pressed.
bool button(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size,
            const std::string &label, Variant variant, bool enabled,
            float px) {
  ImGui::SetCursorScreenPos(min);
  ImGui::PushID(id);
  const bool pressed = ImGui::InvisibleButton("##b", size) && enabled;
  const bool hovered = enabled && ImGui::IsItemHovered();
  const bool held = enabled && ImGui::IsItemActive();
  ImGui::PopID();
  if (enabled && ImGui::IsItemHovered()) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }

  const ImVec2 max(min.x + size.x, min.y + size.y);
  const float r = size.y * 0.5f;
  const Palette &p = canvas.p;
  ImU32 bg = 0;
  ImU32 fg = p.accent;
  ImU32 edge = 0;
  switch (variant) {
  case Variant::filled:
    bg = p.accent;
    fg = p.on_accent;
    break;
  case Variant::tonal:
    bg = p.tonal;
    fg = p.on_tonal;
    break;
  case Variant::outlined:
    edge = p.outline;
    fg = p.accent;
    break;
  case Variant::text:
    fg = p.accent;
    break;
  case Variant::warn:
    bg = p.warn;
    fg = p.on_warn;
    break;
  }
  if (!enabled) {
    // Material's disabled roles: 12% of the text colour behind 38% of it.
    bg = (variant == Variant::text || variant == Variant::outlined)
             ? 0
             : faded(p.text, 0.12f);
    edge = variant == Variant::outlined ? faded(p.text, 0.12f) : 0;
    fg = faded(p.text, 0.38f);
  }
  if (bg != 0) {
    canvas.draw->AddRectFilled(min, max, bg, r);
  }
  if (hovered || held) {
    canvas.draw->AddRectFilled(min, max, faded(fg, held ? 0.16f : 0.08f), r);
  }
  if (edge != 0) {
    canvas.draw->AddRect(min, max, edge, r, 1.0f);
  }
  const float size_px = canvas.css(px);
  const ImVec2 text_size = measure(canvas.face.semibold, size_px, label);
  canvas.draw->AddText(canvas.face.semibold, size_px,
                       ImVec2(min.x + (size.x - text_size.x) * 0.5f,
                          centred(min.y, size.y, size_px)),
                   fg, label.c_str());
  return pressed;
}
// A sunken pill entry field, the FMS scratchpad look. Returns true when Enter
// was pressed in it.
bool field(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size, char *buffer,
           std::size_t capacity, const FieldOptions &options) {
  const Palette &p = canvas.p;
  const float px = canvas.css(15.0f);
  const float pad_x = 14.0f;
  const ImVec2 max(min.x + size.x, min.y + size.y);
  const float r = size.y * 0.5f;

  ImGui::PushID(id);
  const ImGuiID input_id = ImGui::GetID("##f");
  const bool focused = ImGui::GetActiveID() == input_id;
  const float alpha = options.enabled ? 1.0f : 0.5f;
  canvas.draw->AddRectFilled(min, max, faded(p.glass_well, alpha), r);
  if (focused) {
    // The focus ring: the accent edge with a soft halo, as the CSS had it.
    canvas.draw->AddRect(ImVec2(min.x - 3.0f, min.y - 3.0f),
                         ImVec2(max.x + 3.0f, max.y + 3.0f),
                     faded(p.accent, 0.22f), r + 3.0f, 3.0f);
    canvas.draw->AddRect(min, max, p.accent, r, 1.0f);
  } else {
    canvas.draw->AddRect(min, max, faded(p.border_strong, alpha), r, 1.0f);
  }

  ImGui::PushFont(canvas.face.regular, px);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                      ImVec2(0.0f, (size.y - px) * 0.5f));
  ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_Text,
                        faded(options.readout ? p.accent : p.text, alpha));
  ImGui::PushStyleColor(ImGuiCol_TextDisabled, faded(p.text_dim, 0.7f * alpha));
  ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, faded(p.accent, 0.30f));
  ImGui::PushStyleColor(ImGuiCol_InputTextCursor, p.accent);
  ImGui::SetCursorScreenPos(ImVec2(min.x + pad_x, min.y));
  ImGui::SetNextItemWidth(size.x - pad_x * 2.0f);
  ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue;
  if (options.password) {
    flags |= ImGuiInputTextFlags_Password;
  }
  if (!options.enabled) {
    ImGui::BeginDisabled();
  }
  const bool entered =
      ImGui::InputTextWithHint("##f", options.hint, buffer, capacity, flags);
  if (!options.enabled) {
    ImGui::EndDisabled();
  }
  ImGui::PopStyleColor(7);
  ImGui::PopStyleVar(2);
  ImGui::PopFont();
  ImGui::PopID();
  if (entered) {
    // Enter sends and gives the keyboard back to the sim: a pilot types a
    // transmission, not an essay, and their next key is probably a command.
    ImGui::ClearActiveID();
  }
  return entered;
}

std::string trimmed(const char *buffer) {
  std::string value(buffer);
  const auto first = value.find_first_not_of(" \t");
  if (first == std::string::npos) {
    return "";
  }
  const auto last = value.find_last_not_of(" \t");
  return value.substr(first, last - first + 1);
}

void set_buffer(char *buffer, std::size_t capacity, const std::string &value) {
  std::snprintf(buffer, capacity, "%s", value.c_str());
}

// Wrapped prose, held to a reading measure. Returns its height.
float paragraph(const Canvas &canvas, ImVec2 pos, float width, const std::string &value,
                ImU32 colour, float px, float line_height) {
  const float size = canvas.css(px);
  const float line = px * line_height;
  float y = pos.y;
  for (const std::string &part :
       wrap_lines(canvas.face.regular, size, value, width)) {
    canvas.draw->AddText(canvas.face.regular, size,
                         ImVec2(pos.x, centred(y, line, size)), colour,
                     part.c_str());
    y += line;
  }
  return y - pos.y;
}

float paragraph_height(const Canvas &canvas, float width, const std::string &value,
                       float px, float line_height) {
  return static_cast<float>(
             wrap_lines(canvas.face.regular, canvas.css(px), value, width).size()) *
         px * line_height;
}
// How wide a segmented chooser of these labels is, which is what the row above
// needs to know before it can place anything beside one.
float segmented_width(const Canvas &canvas, const std::vector<std::string> &labels) {
  const float px = canvas.css(12.0f);
  float width = 6.0f + 2.0f * static_cast<float>(labels.size() - 1);
  for (const std::string &label : labels) {
    width += measure(canvas.face.semibold, px, label).x + 24.0f;
  }
  return width;
}

// A segmented chooser starting at `left`. Returns which is chosen.
int segmented_at(const Canvas &canvas, const char *id, float left, float y,
                 const std::vector<std::string> &labels, int selected, float *out_width,
                 bool enabled) {
  const Palette &p = canvas.p;
  const float px = canvas.css(12.0f);
  const float height = 28.0f;
  const float width = segmented_width(canvas, labels);
  const ImVec2 min(left, y);
  const ImVec2 max(left + width, y + height);
  canvas.draw->AddRectFilled(min, max, p.glass_well, height * 0.5f);
  canvas.draw->AddRect(min, max, p.border, height * 0.5f, 1.0f);
  int chosen = selected;
  float x = min.x + 3.0f;
  for (int i = 0; i < static_cast<int>(labels.size()); ++i) {
    const std::string &label = labels[static_cast<std::size_t>(i)];
    const float tw = measure(canvas.face.semibold, px, label).x;
    const ImVec2 bmin(x, y + 3.0f);
    const ImVec2 bsize(tw + 24.0f, height - 6.0f);
    const ImVec2 bmax(bmin.x + bsize.x, bmin.y + bsize.y);
    ImGui::SetCursorScreenPos(bmin);
    ImGui::PushID(i);
    if (ImGui::InvisibleButton(id, bsize) && enabled) {
      chosen = i;
    }
    const bool hovered = enabled && ImGui::IsItemHovered();
    ImGui::PopID();
    ImU32 fg = enabled ? p.text_dim : faded(p.text, 0.38f);
    if (i == selected) {
      canvas.draw->AddRectFilled(bmin, bmax, p.accent_container, bsize.y * 0.5f);
      fg = enabled ? p.on_accent_container : faded(p.text, 0.38f);
    } else if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      canvas.draw->AddRectFilled(bmin, bmax, faded(p.accent, 0.08f), bsize.y * 0.5f);
      fg = p.text;
    }
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(bmin.x + 12.0f, centred(bmin.y, bsize.y, px)),
                         fg, label.c_str());
    x += bsize.x + 2.0f;
  }
  if (out_width != nullptr) {
    *out_width = width;
  }
  return chosen;
}

// A segmented chooser, the tabs' look at a smaller size, ending at `right`.
// Returns which is chosen.
int segmented(const Canvas &canvas, const char *id, float right, float y,
              const std::vector<std::string> &labels, int selected, float *out_width,
              bool enabled) {
  return segmented_at(canvas, id, right - segmented_width(canvas, labels), y, labels, selected,
                      out_width, enabled);
}
void card(const Canvas &canvas, ImVec2 min, ImVec2 max) {
  canvas.draw->AddRectFilled(min, max, canvas.p.glass_card, kRadiusLg);
  canvas.draw->AddRect(min, max, canvas.p.border, kRadiusLg, 1.0f);
}

} // namespace zoal_atc::ui::panel
