#include "panel/canvas.hpp"
#include "panel/theme.hpp"
#include "kit.hpp"

// The panel's palette, one per theme, and the seat colour a HudTone maps to.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

Palette graphite() {
  Palette p{};
  p.glass = rgba(0x19191b, 0.90f);
  p.surface = rgba(0x222224);
  p.raised = rgba(0x2d2d30);
  p.surface_comm = rgba(0xfff8f0, 0.07f);
  p.glass_card = rgba(0xfff8f0, 0.045f);
  p.glass_well = rgba(0x000000, 0.22f);
  p.border = rgba(0xfff8f0, 0.08f);
  p.border_strong = rgba(0xfff8f0, 0.15f);
  p.text = rgba(0xefebe5);
  p.text_dim = rgba(0xa6a099);
  p.text_feed = rgba(0xd8d2ca);
  p.accent = rgba(0xefb45c);
  p.on_accent = rgba(0x2e1f06);
  p.accent_container = rgba(0x3d3121);
  p.on_accent_container = rgba(0xf8dcb2);
  p.tonal = rgba(0x2c3529);
  p.on_tonal = rgba(0xd3ecca);
  p.outline = rgba(0x4a4845);
  p.active = rgba(0xa9d39f);
  p.warn = rgba(0xff9b6a);
  p.on_warn = rgba(0x2b1206);
  p.warn_surface = rgba(0x3a2419);
  p.danger = rgba(0xff8a7a);
  p.pilot_bubble = rgba(0xa9d39f, 0.13f);
  p.pilot_border = rgba(0xa9d39f, 0.26f);
  p.delivery = rgba(0xc4b3e6);
  p.seat = rgba(0xe8a989);
  p.tower = rgba(0x9fc4e8);
  p.shadow = rgba(0x000000, 0.45f);
  return p;
}

Palette daylight() {
  Palette p{};
  p.glass = rgba(0xf2eee7, 0.92f);
  p.surface = rgba(0xfbf8f3);
  p.raised = rgba(0xe8e2d8);
  p.surface_comm = rgba(0xffffff, 0.72f);
  p.glass_card = rgba(0xffffff, 0.55f);
  p.glass_well = rgba(0x463219, 0.06f);
  p.border = rgba(0x463219, 0.12f);
  p.border_strong = rgba(0x463219, 0.21f);
  p.text = rgba(0x27231e);
  p.text_dim = rgba(0x6b6358);
  p.text_feed = rgba(0x3d3731);
  p.accent = rgba(0xa35d08);
  p.on_accent = rgba(0xffffff);
  p.accent_container = rgba(0xf2dab4);
  p.on_accent_container = rgba(0x48290a);
  p.tonal = rgba(0xd6e9cf);
  p.on_tonal = rgba(0x12300f);
  p.outline = rgba(0xc6bdb0);
  p.active = rgba(0x3b7738);
  p.warn = rgba(0xc0561d);
  p.on_warn = rgba(0xffffff);
  p.warn_surface = rgba(0xfae2d3);
  p.danger = rgba(0xb93a2a);
  p.pilot_bubble = rgba(0x3b7738, 0.12f);
  p.pilot_border = rgba(0x3b7738, 0.28f);
  p.delivery = rgba(0x6d53a6);
  p.seat = rgba(0xad552a);
  p.tower = rgba(0x2d6a9b);
  p.shadow = rgba(0x463219, 0.22f);
  return p;
}

Palette night() {
  Palette p{};
  p.glass = rgba(0x0e0c0b, 0.92f);
  p.surface = rgba(0x161312);
  p.raised = rgba(0x1f1b18);
  p.surface_comm = rgba(0xffebd7, 0.05f);
  p.glass_card = rgba(0xffebd7, 0.035f);
  p.glass_well = rgba(0x000000, 0.30f);
  p.border = rgba(0xffebd7, 0.07f);
  p.border_strong = rgba(0xffebd7, 0.12f);
  p.text = rgba(0xc8b8a7);
  p.text_dim = rgba(0x85776a);
  p.text_feed = rgba(0xb4a493);
  p.accent = rgba(0xcc8748);
  p.on_accent = rgba(0x1e1004);
  p.accent_container = rgba(0x33241a);
  p.on_accent_container = rgba(0xe4c09d);
  p.tonal = rgba(0x1f271c);
  p.on_tonal = rgba(0xbfd4b6);
  p.outline = rgba(0x3b332d);
  p.active = rgba(0x8cab81);
  p.warn = rgba(0xd8844f);
  p.on_warn = rgba(0x1f0c03);
  p.warn_surface = rgba(0x2a1a10);
  p.danger = rgba(0xd4705f);
  p.pilot_bubble = rgba(0x8cab81, 0.11f);
  p.pilot_border = rgba(0x8cab81, 0.22f);
  p.delivery = rgba(0xa394c0);
  p.seat = rgba(0xc48b70);
  p.tower = rgba(0x8aa5c0);
  p.shadow = rgba(0x000000, 0.55f);
  return p;
}

const Palette &palette(HudTheme theme) {
  static const Palette kGraphite = graphite();
  static const Palette kDaylight = daylight();
  static const Palette kNight = night();
  switch (theme) {
  case HudTheme::daylight:
    return kDaylight;
  case HudTheme::night:
    return kNight;
  case HudTheme::graphite:
    break;
  }
  return kGraphite;
}
ImU32 seat_colour(const Palette &p, HudTone tone) {
  switch (tone) {
  case HudTone::pilot:
    return p.active;
  case HudTone::delivery:
    return p.delivery;
  case HudTone::surface:
    return p.seat;
  case HudTone::tower:
    return p.tower;
  case HudTone::radar:
    return p.accent;
  case HudTone::advisory:
  case HudTone::atc:
    break;
  }
  return p.text_dim;
}

} // namespace zoal_atc::ui::panel
