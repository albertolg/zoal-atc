#ifndef ZOAL_ATC_TELEMETRY_OWNSHIP_IDENTITY_HPP
#define ZOAL_ATC_TELEMETRY_OWNSHIP_IDENTITY_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Who this aircraft is, as X-Plane says: slot 0 of the TCAS arrays.
//
// The plugin reads slot 0 and nothing else. The other slots are the traffic
// around the aircraft, and the console no longer asks for them: everything
// near a pilot is either another pilot, who reports their own position, or an
// aircraft the console flies itself (docs/architecture/traffic.md in the
// console repository). Reporting what the simulator's TCAS sees is what made
// a multiplayer layer's injected traffic flood every frequency with alerts.
//
// SDK-free: the reads are glue in xplane_plugin.cpp.
namespace zoal_atc::telemetry {

// Width of one record in the `byte[512]` string arrays: 7 characters + NUL.
inline constexpr int kTcasStringSlotWidth = 8;

// AircraftIdentity rides with authoritative ownship telemetry so the console
// never has to borrow identity from anywhere else.
struct AircraftIdentity {
  std::int32_t mode_s_id = 0;
  std::string callsign;
  std::string icao_type;
};

// ownship_identity is slot 0: the Mode S id the simulator gave it, and the
// first record of the flight_id and icao_type blobs.
AircraftIdentity ownship_identity(std::int32_t mode_s_id,
                                  const std::vector<char> &flight_id,
                                  const std::vector<char> &icao_type);

// tcas_string_at reads one fixed-width record out of a byte[512] array,
// stopping at the first NUL and keeping only printable ASCII. An out-of-range
// index, or a slot holding nothing usable, yields "".
std::string tcas_string_at(const std::vector<char> &blob, int index,
                           int slot_width = kTcasStringSlotWidth);

// held_callsign is the ownship callsign to report: the one slot 0 holds now,
// or, while it holds none, the last it held. Slot 0 is the simulator's TCAS
// array, which multiplayer and traffic plugins also write. Into Sydney on
// 10 November it went blank on the ground after landing, the console then held
// a flight with no callsign, and every Ground transmission addressed nobody.
// A different callsign replaces the held one at once: that is the pilot
// changing it, not the array forgetting it.
std::string held_callsign(const std::string &read, std::string &last);

// The longest callsign this plugin will report, and so the longest it stores.
// Comfortably more than an airline's, and short enough that a formation callsign
// still fits on the label every other pilot reads.
inline constexpr std::size_t kCallsignMaxLength = 12;

// normalise_callsign is a callsign the way ATC reads it: upper cased, letters
// and digits only, separated by single spaces, with the ends trimmed. It is
// the one place a typed callsign is cleaned, so that what the config holds,
// what goes on the wire and what the field shows back are all the same string.
//
// A separator -- a space, a tab, a dash, an underscore -- becomes one space and
// one at either end becomes nothing, so "  dal-123  " is DAL 123. Anything
// else outside letters and digits is dropped rather than turned into a space:
// "DAL\"123" is a mis-typed DAL123, and the value is interpolated into a
// telemetry frame, drawn on every other pilot's screen, and handed to a
// synthesiser that says it out loud.
//
// It does not apply the length limit; refusing one that is too long is the
// caller's decision, and shortening a hand-edited config line is another's.
std::string normalise_callsign(std::string_view text);

// group_flight_callsign is the ownship callsign to report (x-z7a/zoal-atc#95).
//
// Group flight mode is for people flying together for the fun of it. The
// callsign they typed is who they are; the one slot 0 holds -- put there by a
// dispatcher plugin from a SimBrief plan they may not be flying -- is not. On,
// with a callsign stored, that is what is reported. Off, or with nothing
// stored, the simulator's is, exactly as before.
//
// `own` is expected to have been through normalise_callsign before it is stored;
// this only chooses, so that the choice can be tested on its own.
std::string group_flight_callsign(const std::string &held, bool group_flight,
                                  std::string_view own);

} // namespace zoal_atc::telemetry

#endif // ZOAL_ATC_TELEMETRY_OWNSHIP_IDENTITY_HPP
