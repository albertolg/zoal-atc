#include "zoal_atc/telemetry/ownship_identity.hpp"
#include "zoal_atc/telemetry/telemetry_frame.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace zoal_atc::telemetry;

namespace {

void require(bool condition, const std::string &message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

void require_contains(const std::string &haystack, const std::string &needle,
                      const std::string &message) {
  require(haystack.find(needle) != std::string::npos,
          message + " (missing `" + needle + "` in `" + haystack + "`)");
}

std::vector<char> blob_of(const std::vector<std::string> &slots) {
  std::vector<char> blob(64 * kTcasStringSlotWidth, '\0');
  for (std::size_t s = 0; s < slots.size(); ++s) {
    for (std::size_t i = 0; i < slots[s].size() && i < kTcasStringSlotWidth; ++i) {
      blob[s * kTcasStringSlotWidth + i] = slots[s][i];
    }
  }
  return blob;
}

void identity_comes_from_slot_zero() {
  const auto got = ownship_identity(0x00001F, blob_of({"JIA5419", "ACA123"}),
                                    blob_of({"SR22", "B738"}));
  require(got.mode_s_id == 0x00001F, "ownship Mode S");
  require(got.callsign == "JIA5419", "ownship callsign comes from slot 0");
  require(got.icao_type == "SR22", "ownship type comes from slot 0");
}

// An unterminated 8-byte record must not run into the next one, and non-ASCII
// bytes must not corrupt the frame.
void records_are_fixed_width_and_sanitised() {
  auto blob = blob_of({"XXXXXXXX", "", "NEXTSLT"});
  blob[1 * kTcasStringSlotWidth] = static_cast<char>(0x01);
  blob[1 * kTcasStringSlotWidth + 1] = static_cast<char>(0xFF);
  require(tcas_string_at(blob, 0) == "XXXXXXXX", "stops at the slot boundary");
  require(tcas_string_at(blob, 1).empty(), "unprintable bytes yield nothing");
  require(tcas_string_at(blob, 2) == "NEXTSLT", "the following slot is intact");
  require(tcas_string_at(blob, 99).empty(), "out-of-range index yields empty");
  require(tcas_string_at(blob, -1).empty(), "negative index yields empty");
}

// Into Sydney slot 0 went blank on the ground after landing, and the console
// was left with a flight called nothing.
void a_blank_slot_keeps_the_last_callsign() {
  std::string last;
  require(held_callsign("", last).empty(), "nothing held yet is nothing");
  require(held_callsign("ANZ1551", last) == "ANZ1551", "read as it is");
  require(held_callsign("", last) == "ANZ1551", "a blank slot keeps the callsign");
  require(held_callsign("ANZ1552", last) == "ANZ1552", "a new one replaces it at once");
}

// A callsign as typed goes out as ATC reads it, and never as anything that
// could forge a field of its own once it is on the wire and on other pilots'
// screens.
void a_typed_callsign_is_cleaned() {
  require(normalise_callsign("DAL123") == "DAL123", "already clean");
  require(normalise_callsign("dal123") == "DAL123", "upper cased");
  require(normalise_callsign("  DAL123  ") == "DAL123", "the ends are trimmed");
  require(normalise_callsign("DAL   123") == "DAL 123", "a run folds to one");
  require(normalise_callsign("DAL-123") == "DAL 123", "a dash is a space");
  require(normalise_callsign("  -DAL_123-  ") == "DAL 123", "separators at the ends");
  require(normalise_callsign("F LYING 1") == "F LYING 1", "a space is kept");
  require(normalise_callsign("") == "", "nothing is nothing");
  require(normalise_callsign("   ") == "", "only separators is nothing");
  // A quote or a backslash here would close the field it is interpolated into.
  require(normalise_callsign("DAL\"123") == "DAL123", "a quote is dropped");
  require(normalise_callsign("DAL\\123") == "DAL123", "a backslash is dropped");
  // A separator is a space; anything else is dropped, so a stray character
  // cannot join two halves of a callsign with a gap the pilot did not type.
  require(normalise_callsign("DAL\tTXT123") == "DAL TXT123", "a tab is a space");
  require(normalise_callsign("DAL\nTXT123") == "DALTXT123",
          "a control character is dropped");
}

// Flying with friends: the callsign the pilot typed is who they are, and the
// one a dispatcher plugin put in slot 0 from a plan they are not flying is not.
void group_flight_reports_the_callsign_typed() {
  require(group_flight_callsign("DAL123", true, "FLYING1") == "FLYING1",
          "the typed one wins");
  require(group_flight_callsign("DAL123", false, "FLYING1") == "DAL123",
          "off, the simulator's is reported");
  // On, but nothing typed: there is nothing to report but the simulator's.
  require(group_flight_callsign("DAL123", true, "") == "DAL123",
          "on with an empty callsign keeps the simulator's");
  require(group_flight_callsign("", false, "") == "", "nothing is nothing");
  require(group_flight_callsign("", true, "FLYING1") == "FLYING1",
          "it also stands in for a blank slot");
  // A stored callsign that normalises to nothing must never be stored, so the
  // empty check above is the whole of the guard; this is the shape it saves.
  require(normalise_callsign("###") == "", "no usable characters is nothing");
  require(group_flight_callsign("DAL123", true, normalise_callsign("###")) ==
              "DAL123", "so the simulator's is reported instead");
}

// The plugin no longer reports the traffic around it. The block stays on the
// frame, because a console that predates this reads its status, and it says
// what is true: there is no feed.
void the_frame_reports_no_traffic_feed() {
  TelemetrySnapshot s;
  const std::string frame = build_telemetry_frame(s, "sess-1");
  require_contains(frame, "\"traffic_status\":\"unavailable\"", "status key");
  require_contains(frame, "\"traffic\":[]", "empty array still present");
}

} // namespace

int main() {
  identity_comes_from_slot_zero();
  records_are_fixed_width_and_sanitised();
  a_blank_slot_keeps_the_last_callsign();
  a_typed_callsign_is_cleaned();
  group_flight_reports_the_callsign_typed();
  the_frame_reports_no_traffic_feed();
  std::cout << "ownship_identity_test: ok\n";
  return 0;
}
