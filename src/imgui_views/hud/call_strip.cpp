#include "hud/call_strip.hpp"

#include "zoal_atc/gui/hud_layout.hpp"
#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace zoal_atc::ui::hud {

using gui::HudSession;

namespace {

constexpr float kCallHeight = 26.0f;
constexpr float kCallGap = 4.0f;
constexpr float kCallPadX = 11.0f;
constexpr float kCallPx = 12.0f;
// How many calls the strip shows at once when a transcript hangs under it.
constexpr int kStripCalls = 5;
constexpr float kArrowHeight = 18.0f;

struct CallButton {
  std::string key;
  std::string label;
  bool readback = false;
  bool in_flight = false;
  // A choice: pressing it shows its options rather than making a call.
  bool choice = false;
  bool open = false;
  // The entry the call menu's light is on, when it is being walked with
  // buttons; and "No action", which that menu ends with.
  bool lit = false;
  bool none = false;
  float width = 0.0f;
};

// One pill: hovered, filled for the readback, dimmed while it is in flight,
// ringed and tinted while the call menu's light is on it. Returns whether it
// was clicked. `clip` is the visible part of the strip, so a button scrolled
// out of sight cannot be pressed.
bool call_pill(const Canvas &c, const char *id, ImVec2 min, float width, const std::string &english,
               Icon glyph, bool filled, bool enabled, ImVec4 clip, bool lit = false) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  // A button's label in the pilot's language; what it says on the radio is
  // the console's and is not this.
  const std::string label = gui::tr(english);
  const ImVec2 max(min.x + width, min.y + kCallHeight);
  const ImVec2 hit_min(std::max(min.x, clip.x), std::max(min.y, clip.y));
  const ImVec2 hit_max(std::min(max.x, clip.z), std::min(max.y, clip.w));
  bool hovered = false;
  bool clicked = false;
  if (hit_max.x - hit_min.x > 1.0f && hit_max.y - hit_min.y > 1.0f) {
    clicked = hit(id, hit_min, ImVec2(hit_max.x - hit_min.x, hit_max.y - hit_min.y), &hovered);
  }
  const float alpha = enabled ? 1.0f : 0.45f;
  ImU32 fg = rgba(p.text);
  ImU32 glyph_colour = rgba(p.accent);
  if (filled) {
    draw->AddRectFilled(min, max, faded(rgba(p.accent, 0.88f), alpha), kCallHeight * 0.5f);
    fg = rgba(p.sunken);
    glyph_colour = fg;
  } else {
    draw->AddRectFilled(min, max, faded(rgba(p.raised, 0.55f), alpha), kCallHeight * 0.5f);
    draw->AddRect(min, max, faded(edge(p), alpha), kCallHeight * 0.5f, 1.0f);
  }
  if (lit) {
    // The light is a ring in the accent, thicker than the open choice's, over
    // a tint that shows on the readback's fill as well as on the glass.
    if (!filled) {
      draw->AddRectFilled(min, max, rgba(p.accent, 0.30f), kCallHeight * 0.5f);
    }
    draw->AddRect(min, max, rgba(p.accent), kCallHeight * 0.5f, 3.0f);
  }
  if (hovered && enabled) {
    draw->AddRect(min, max, rgba(p.accent, 0.9f), kCallHeight * 0.5f, 1.5f);
  }
  const float mid = min.y + kCallHeight * 0.5f;
  float tx = min.x + kCallPadX;
  if (glyph != Icon::menu) {
    icon(draw, glyph, ImVec2(tx, mid - kIcon * 0.5f), kIcon, faded(glyph_colour, alpha));
    tx += kIcon + 5.0f;
  }
  if (!label.empty()) {
    draw->AddText(c.face.semibold, c.css(kCallPx), ImVec2(tx, mid - c.css(kCallPx) * 0.5f),
                  faded(fg, alpha), label.c_str());
  }
  return clicked && enabled;
}

// One of the strip's calls: the glyph it takes, and the ring it wears while
// its options are open (ringed rather than filled, because filled is the
// readback's).
void call_button(const Canvas &c, const CallButton &button, int index, ImVec2 pos, float width,
                 ImVec4 clip) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  const std::string id = "call" + std::to_string(index);
  const Icon glyph = button.readback ? Icon::check
                     : button.choice ? Icon::arrow_down
                     : button.none   ? Icon::close
                                     : Icon::menu;
  if (call_pill(c, id.c_str(), pos, width, button.label, glyph, button.readback, !button.in_flight,
                clip, button.lit)) {
    c.state.pressed_call = button.key;
  }
  if (button.open) {
    draw->AddRect(pos, ImVec2(pos.x + width, pos.y + kCallHeight), rgba(p.accent),
                  kCallHeight * 0.5f, 2.0f);
  }
}

// A wide, flat button with a chevron, for scrolling the call strip. The
// chevron points the way the strip scrolls: down and up in the vertical strip,
// back and ahead in the horizontal one. Dimmed and unpressable when there is
// nothing further that way.
bool scroll_arrow(const Canvas &c, const char *id, ImVec2 min, float width, bool down, bool enabled,
                  bool across = false) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  bool hovered = false;
  const bool clicked = hit(id, min, ImVec2(width, kArrowHeight), &hovered);
  const ImVec2 max(min.x + width, min.y + kArrowHeight);
  const bool lit = hovered && enabled;
  const float alpha = enabled ? 1.0f : 0.3f;
  draw->AddRectFilled(min, max, faded(rgba(p.raised, lit ? 0.95f : 0.7f), alpha),
                      kArrowHeight * 0.5f);
  draw->AddRect(min, max, faded(lit ? rgba(p.accent, 0.9f) : edge(p), alpha), kArrowHeight * 0.5f,
                1.0f);
  const ImVec2 centre(min.x + width * 0.5f, min.y + kArrowHeight * 0.5f);
  // The unit vector towards the end the chevron points at; the chevron is
  // drawn square to it, three forward and five back across.
  const float dx = across ? (down ? -1.0f : 1.0f) : 0.0f;
  const float dy = across ? 0.0f : (down ? 1.0f : -1.0f);
  const ImVec2 points[] = {
      ImVec2(centre.x - dy * 5.0f - dx * 3.0f, centre.y - dx * 5.0f - dy * 3.0f),
      ImVec2(centre.x + dx * 3.0f, centre.y + dy * 3.0f),
      ImVec2(centre.x + dy * 5.0f - dx * 3.0f, centre.y + dx * 5.0f - dy * 3.0f)};
  draw->AddPolyline(points, 3, faded(rgba(p.accent), alpha), 2.0f);
  return clicked && enabled;
}

float pill_width(const Canvas &c, const std::string &english, bool with_icon) {
  const std::string label = gui::tr(english);
  float width = kCallPadX * 2.0f;
  if (with_icon) {
    width += kIcon + (label.empty() ? 0.0f : 5.0f);
  }
  if (!label.empty()) {
    width += measure(c.face.semibold, c.css(kCallPx), label).x;
  }
  return width;
}

// strip_tail is what hangs under the strip: the open choice's options and
// the last press's error.
float strip_tail(const Canvas &c, HudSession &session, float right, float y, float strip_w,
                 float *widest) {
  const Palette &p = c.p;
  const float most = widest_row();
  // The open choice's options, in a column under the strip: as wide as the
  // strip, or as its widest option when that is more. Eight at most.
  if (const gui::HudCallItem *open = session.open_choice()) {
    y += kGap;
    // The call menu walked with buttons ends its options with "No action".
    const bool picking = session.picking();
    const std::string lit = session.pick_lit();
    float option_w = strip_w;
    for (const gui::HudCallItem &option : open->options) {
      option_w = std::max(option_w, pill_width(c, option.label, false));
    }
    if (picking) {
      option_w = std::max(option_w, pill_width(c, "No action", true));
    }
    option_w = std::min(option_w, most);
    *widest = std::max(*widest, option_w);
    const float left_edge = right - option_w;
    const ImVec4 all(left_edge, y, right, y + 400.0f);
    int index = 0;
    for (const gui::HudCallItem &option : open->options) {
      const std::string id = "option" + std::to_string(index++);
      if (call_pill(c, id.c_str(), ImVec2(left_edge, y), option_w, option.label, Icon::menu, false,
                    !session.call_in_flight(option.key) && session.may_key_up(), all,
                    picking && lit == option.key)) {
        c.state.pressed_call = option.key;
      }
      y += kCallHeight + kCallGap;
    }
    if (picking) {
      if (call_pill(c, "option_none", ImVec2(left_edge, y), option_w, "No action", Icon::close,
                    false, true, all, lit == gui::kHudPickNone)) {
        c.state.pressed_call = gui::kHudPickNone;
      }
      y += kCallHeight + kCallGap;
    }
    if (!open->options.empty()) {
      y -= kCallGap;
    }
  }

  if (!session.call_error().empty()) {
    const std::string shown =
        fit(c.face.semibold, c.css(kActionPx), session.call_error(), most - 20.0f);
    const float w = measure(c.face.semibold, c.css(kActionPx), shown).x;
    y += 4.0f;
    bool hovered = false;
    if (hit("call_error", ImVec2(right - w - 4.0f, y), ImVec2(w + 4.0f, 18.0f), &hovered)) {
      c.state.pressed_dismiss_call = true;
    }
    text(c, c.face.semibold, c.css(kActionPx), ImVec2(right - w - 2.0f, y + 2.0f), rgba(p.danger),
         shown);
    y += 18.0f;
    *widest = std::max(*widest, w + 4.0f);
  }
  return y;
}

// What either arrangement of the strip is made of.
struct StripContent {
  // Nothing to press: no strip is drawn.
  bool nothing = true;
  // The channel the pilot was sent to, which is the button that does not
  // scroll.
  bool has_next = false;
  std::string next_label;
  float next_width = 0.0f;
  // The call menu walked with buttons: whether it is being, and which entry
  // the light is on.
  bool picking = false;
  std::string lit;
  std::vector<CallButton> calls;
};

StripContent strip_content(const Canvas &c, const HudSession &session) {
  StripContent content;
  const gui::HudCallMenu *menu = session.calls();
  content.has_next = menu != nullptr && menu->next_frequency_hz != 0 &&
                     menu->next_frequency_hz != session.active_hz();
  content.nothing = (menu == nullptr || menu->items.empty()) && !content.has_next;
  if (content.nothing) {
    return content;
  }
  if (content.has_next) {
    content.next_label = gui::format_mhz(menu->next_frequency_hz);
    content.next_width = pill_width(c, content.next_label, true);
  }
  content.picking = session.picking();
  content.lit = session.pick_lit();

  if (menu != nullptr) {
    for (const gui::HudCallItem &item : menu->items) {
      // Shut while another voice is on the channel (x-z7a/atc#1143).
      CallButton button{item.key, item.label, item.readback,
                        session.call_in_flight(item.key) || !session.may_key_up()};
      button.choice = !item.options.empty();
      button.open = button.choice && session.open_choice() != nullptr &&
                    session.open_choice()->key == item.key;
      button.lit = content.picking && content.lit == item.key;
      button.width = pill_width(c, button.label, button.readback || button.choice);
      content.calls.push_back(std::move(button));
    }
  }
  if (content.picking && session.open_choice() == nullptr) {
    // The menu ends with "No action", which leaves it without a call. With a
    // choice open it ends its options instead (strip_tail).
    CallButton none{gui::kHudPickNone, "No action", false, false};
    none.none = true;
    none.lit = content.lit == gui::kHudPickNone;
    none.width = pill_width(c, none.label, true);
    content.calls.push_back(std::move(none));
  }
  return content;
}

// The channel the pilot was sent to, as the strip's first button.
void next_frequency_pill(const Canvas &c, const StripContent &content, ImVec2 pos, float width,
                         ImVec4 clip) {
  if (call_pill(c, "next_frequency", pos, width, content.next_label, Icon::arrow_down, false, true,
                clip, content.picking && content.lit == gui::kHudPickNext)) {
    c.state.pressed_next = true;
  }
}

// The vertical strip: a column as wide as its widest button, down the right of
// the screen. The channel the pilot was sent to sits at the top; the calls
// scroll up and down, by the arrows at the strip's ends or the wheel, when
// there are more than kStripCalls of them beside a transcript.
float call_strip_vertical(const Canvas &c, HudSession &session, float right, float y,
                          float *widest) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  const StripContent content = strip_content(c, session);
  if (content.nothing) {
    return y;
  }
  const bool has_next = content.has_next;
  const std::string &lit = content.lit;
  const std::vector<CallButton> &calls = content.calls;
  float column_w = content.next_width;
  for (const CallButton &button : calls) {
    column_w = std::max(column_w, button.width);
  }

  // Every button in the column is as wide as the widest, so they line up.
  const float most = widest_row();
  const float pad = 3.0f;
  const float strip_w = std::min(most, column_w + pad * 2.0f);
  const float inner_w = strip_w - pad * 2.0f;
  const float count = static_cast<float>(calls.size());
  const float calls_h = calls.empty() ? 0.0f : count * kCallHeight + (count - 1.0f) * kCallGap;

  // With no transcript under it the room is the strip's: every call in the
  // column, with nothing to scroll. Beside a transcript the column is cut at
  // kStripCalls and scrolls, an arrow at each end.
  const float view_max = static_cast<float>(kStripCalls) * kCallHeight +
                         static_cast<float>(kStripCalls - 1) * kCallGap;
  const bool overflowing = session.shows_transcript() && calls_h > view_max;
  const float view_h = overflowing ? view_max : calls_h;
  const float overflow = calls_h - view_h;

  float strip_h = pad * 2.0f + view_h;
  if (has_next) {
    strip_h += kCallHeight + (calls.empty() ? 0.0f : kCallGap);
  }
  if (overflowing) {
    strip_h += (kArrowHeight + kCallGap) * 2.0f;
  }

  y += kGap;
  const ImVec2 min(right - strip_w, y);
  const ImVec2 max(right, y + strip_h);
  const float radius = std::min(strip_h * 0.5f, 16.0f);
  glass_panel(c, min, max, radius);

  const float left = min.x + pad;
  const ImVec4 everything(min.x, min.y, max.x, max.y);
  float cy = y + pad;
  if (has_next) {
    next_frequency_pill(c, content, ImVec2(left, cy), inner_w, everything);
    cy += kCallHeight + kCallGap;
  }

  // The calls, scrolled and clipped to the part of the column that is shown.
  const float up_y = cy;
  const float view_top = overflowing ? up_y + kArrowHeight + kCallGap : cy;
  const float down_y = view_top + view_h + kCallGap;
  // The light moved since last frame: scroll to it, so a menu walked with
  // buttons never lights an entry that is out of sight.
  const bool lit_moved = c.state.lit_seen != lit;
  c.state.lit_seen = lit;
  if (overflowing) {
    // A button at each end that scrolls, because a wheel is not something every
    // pilot has (a trackpad in the sim sends none the HUD sees), and a column
    // that only scrolls under one is a column whose last calls cannot be reached.
    ImGuiIO &io = ImGui::GetIO();
    if (ImGui::IsMouseHoveringRect(min, max, false)) {
      c.state.strip_scroll -= io.MouseWheel * 40.0f;
    }
    if (lit_moved) {
      float top = 0.0f;
      for (const CallButton &button : calls) {
        if (button.lit) {
          if (top < c.state.strip_scroll) {
            c.state.strip_scroll = top;
          } else if (top + kCallHeight > c.state.strip_scroll + view_h) {
            c.state.strip_scroll = top + kCallHeight - view_h;
          }
          break;
        }
        top += kCallHeight + kCallGap;
      }
    }
    const float page = std::max(40.0f, view_h * 0.8f);
    const bool can_up = c.state.strip_scroll > 0.5f;
    const bool can_down = c.state.strip_scroll < overflow - 0.5f;
    if (scroll_arrow(c, "strip_up", ImVec2(left, up_y), inner_w, false, can_up)) {
      c.state.strip_scroll -= page;
    }
    if (scroll_arrow(c, "strip_down", ImVec2(left, down_y), inner_w, true, can_down)) {
      c.state.strip_scroll += page;
    }
  }
  c.state.strip_scroll = std::clamp(c.state.strip_scroll, 0.0f, overflow);

  const ImVec4 clip(left, view_top, left + inner_w, view_top + view_h);
  if (overflowing) {
    draw->PushClipRect(ImVec2(clip.x, clip.y), ImVec2(clip.z, clip.w), true);
  }
  float by = view_top - c.state.strip_scroll;
  int index = 0;
  for (const CallButton &button : calls) {
    call_button(c, button, index++, ImVec2(left, by), inner_w, clip);
    by += kCallHeight + kCallGap;
  }
  if (overflowing) {
    draw->PopClipRect();
    // A fade at whichever end has more, so a column that scrolls says so.
    constexpr float kFade = 12.0f;
    const ImU32 solid = rgba(p.sunken, 0.6f);
    const ImU32 clear = rgba(p.sunken, 0.0f);
    if (c.state.strip_scroll < overflow) {
      draw->AddRectFilledMultiColor(ImVec2(clip.x, clip.w - kFade), ImVec2(clip.z, clip.w), clear,
                                    clear, solid, solid);
    }
    if (c.state.strip_scroll > 0.0f) {
      draw->AddRectFilledMultiColor(ImVec2(clip.x, clip.y), ImVec2(clip.z, clip.y + kFade), solid,
                                    solid, clear, clear);
    }
  }
  *widest = std::max(*widest, strip_w);
  c.state.strip_width = strip_w;

  return strip_tail(c, session, right, max.y, strip_w, widest);
}

// The horizontal strip: the arrangement the HUD had before. With no transcript
// under it the room is the strip's, so every call gets a place and the rows
// take as many as they need. Beside one the strip is a single row that
// scrolls, an arrow at each end.
float call_strip_horizontal(const Canvas &c, HudSession &session, float right, float y,
                            float *widest) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  const StripContent content = strip_content(c, session);
  if (content.nothing) {
    return y;
  }
  const bool has_next = content.has_next;
  const float next_w = content.next_width;
  const std::string &lit = content.lit;
  const std::vector<CallButton> &calls = content.calls;
  // What all of it takes in one row, the gaps between them counted.
  float calls_w = 0.0f;
  for (std::size_t i = 0; i < calls.size(); ++i) {
    calls_w += calls[i].width + (i == 0 ? 0.0f : kCallGap);
  }
  const float total_w = next_w + (calls.empty() ? 0.0f : kCallGap) + calls_w;

  const float most = widest_row();
  const float pad = 3.0f;

  if (!session.shows_transcript()) {
    // No transcript under it, so the room is the strip's: every call in rows,
    // as many as it takes, with nothing to scroll.
    const float strip_w = std::min(most, total_w + pad * 2.0f);
    const float inner_left = right - strip_w + pad;
    const float inner_right = right - pad;
    std::vector<ImVec2> at;
    float cx = inner_left;
    float cy = y + kGap + pad;
    auto place = [&](float w) {
      if (cx > inner_left && cx + w > inner_right) {
        cx = inner_left;
        cy += kCallHeight + kCallGap;
      }
      at.emplace_back(cx, cy);
      cx += w + kCallGap;
    };
    if (has_next) {
      place(next_w);
    }
    for (const CallButton &button : calls) {
      place(button.width);
    }
    y += kGap;
    const float strip_h = cy + kCallHeight + pad - y;
    const ImVec2 min(right - strip_w, y);
    const ImVec2 max(right, y + strip_h);
    const float radius = std::min(strip_h * 0.5f, 16.0f);
    glass_panel(c, min, max, radius);
    const ImVec4 everything(min.x, min.y, max.x, max.y);
    std::size_t n = 0;
    if (has_next) {
      next_frequency_pill(c, content, at[n++], next_w, everything);
    }
    int index = 0;
    for (const CallButton &button : calls) {
      call_button(c, button, index++, at[n++], button.width, everything);
    }
    *widest = std::max(*widest, strip_w);
    c.state.strip_width = strip_w;
    return strip_tail(c, session, right, y + strip_h, strip_w, widest);
  }

  const float strip_h = kCallHeight + pad * 2.0f;
  const float strip_w = std::min(most, total_w + pad + strip_h * 0.5f);
  y += kGap;
  const ImVec2 min(right - strip_w, y);
  const ImVec2 max(right, y + strip_h);
  glass_panel(c, min, max, strip_h * 0.5f);

  const float row = y + pad;
  const ImVec4 everything(min.x, min.y, max.x, max.y);
  float x = min.x + pad;
  if (has_next) {
    next_frequency_pill(c, content, ImVec2(x, row), next_w, everything);
    x += next_w + kCallGap;
  }

  // The calls, scrolled and clipped to what is left of the strip. They stop
  // short of the strip's rounded end, so one cut off by the edge is cut by
  // glass rather than by the curve.
  float left = x;
  float end = max.x - strip_h * 0.5f;
  // More calls than fit: a button at each end that scrolls, because a wheel is
  // not something every pilot has (a trackpad in the sim sends none the HUD
  // sees), and a row that only scrolls under one is a row whose last calls
  // cannot be reached.
  const bool overflowing = calls_w > end - left;
  ImVec2 back_at{}, ahead_at{};
  if (overflowing) {
    back_at = ImVec2(left, row);
    left += kArrowHeight + kCallGap;
    ahead_at = ImVec2(max.x - pad - kArrowHeight, row);
    end = ahead_at.x - kCallGap;
  }
  const ImVec4 clip(left, min.y, end, max.y);
  const float visible = std::max(0.0f, clip.z - clip.x);
  const float overflow = std::max(0.0f, calls_w - visible);
  ImGuiIO &io = ImGui::GetIO();
  if (overflow > 0.0f && ImGui::IsMouseHoveringRect(min, max, false)) {
    c.state.strip_scroll -= (io.MouseWheel + io.MouseWheelH) * 40.0f;
  }
  // The light moved since last frame: scroll to it, so a menu walked with
  // buttons never lights an entry that is out of sight.
  const bool lit_moved = c.state.lit_seen != lit;
  c.state.lit_seen = lit;
  if (overflowing) {
    if (lit_moved) {
      float lead = 0.0f;
      for (const CallButton &button : calls) {
        if (button.lit) {
          if (lead < c.state.strip_scroll) {
            c.state.strip_scroll = lead;
          } else if (lead + button.width > c.state.strip_scroll + visible) {
            c.state.strip_scroll = lead + button.width - visible;
          }
          break;
        }
        lead += button.width + kCallGap;
      }
    }
    const float page = std::max(40.0f, visible * 0.8f);
    const bool can_back = c.state.strip_scroll > 0.5f;
    const bool can_ahead = c.state.strip_scroll < overflow - 0.5f;
    if (scroll_arrow(c, "strip_back", back_at, kArrowHeight, false, can_back, true)) {
      c.state.strip_scroll -= page;
    }
    if (scroll_arrow(c, "strip_ahead", ahead_at, kArrowHeight, true, can_ahead, true)) {
      c.state.strip_scroll += page;
    }
  }
  c.state.strip_scroll = std::clamp(c.state.strip_scroll, 0.0f, overflow);

  draw->PushClipRect(ImVec2(clip.x, clip.y), ImVec2(clip.z, clip.w), true);
  float cx = left - c.state.strip_scroll;
  int index = 0;
  for (const CallButton &button : calls) {
    call_button(c, button, index++, ImVec2(cx, row), button.width, clip);
    cx += button.width + kCallGap;
  }
  draw->PopClipRect();
  if (overflow > 0.0f) {
    // A fade at whichever edge has more, so a row that scrolls says so.
    constexpr float kFade = 18.0f;
    const ImU32 solid = rgba(p.sunken, 0.6f);
    const ImU32 clear = rgba(p.sunken, 0.0f);
    if (c.state.strip_scroll < overflow) {
      draw->AddRectFilledMultiColor(ImVec2(clip.z - kFade, row), ImVec2(clip.z, row + kCallHeight),
                                    clear, solid, solid, clear);
    }
    if (c.state.strip_scroll > 0.0f) {
      draw->AddRectFilledMultiColor(ImVec2(clip.x, row), ImVec2(clip.x + kFade, row + kCallHeight),
                                    solid, clear, clear, solid);
    }
  }
  *widest = std::max(*widest, strip_w);
  c.state.strip_width = strip_w;

  return strip_tail(c, session, right, y + strip_h, strip_w, widest);
}

} // namespace

float call_strip(const Canvas &c, HudSession &session, float right, float y, float *widest) {
  if (session.layout() == gui::HudLayout::horizontal) {
    return call_strip_horizontal(c, session, right, y, widest);
  }
  return call_strip_vertical(c, session, right, y, widest);
}

} // namespace zoal_atc::ui::hud
