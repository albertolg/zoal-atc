#ifndef ZOAL_ATC_GUI_LOGBOOK_HPP
#define ZOAL_ATC_GUI_LOGBOOK_HPP

#include "zoal_atc/telemetry/flight_timer.hpp"

#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace zoal_atc::gui {

// Logbook keeps a flight's own conversation with ATC on the pilot's own disk,
// under the plugin folder:
//
//   logbook/<callsign>-<date>.log         in English, always
//   logbook/<language>/<callsign>-<date>.log
//                                          as the pilot heard it, where they
//                                          chose a language other than English
//
// A line is what the console pushes as comm_log: the pilot's own calls and
// what controllers say to them. Overheard lines, other aircraft's exchanges on
// the frequency, are not kept; only the panel and the HUD show those.
// Its English is the line's "english" where the pilot heard another language,
// and its text where they did not; a line with no English beside it — the
// open lookup tier, a typed call — is written in the English file as said.
//
// A flight's lines stand under the plan filed for it and end with its times. The
// plan is written with the flight's first line, so a plan loaded and never flown
// leaves no file. flights.csv, beside the logs, has a row for every flight.
//
// Only the newest files are kept in each folder: keep, 20 unless the pilot
// changed it in Settings. Zero keeps every file, and flights.csv is always kept. A file is a day of one
// callsign's flying, so a second flight the same day continues it.
class Logbook {
public:
  static constexpr std::size_t kDefaultKeep = 20;

  explicit Logbook(std::string root);

  // set_callsign is the flight's callsign as the simulator reports it, which
  // names the file. Until one is known the file is "flight-<date>.log".
  void set_callsign(const std::string &callsign);

  // set_keep is how many files each folder keeps; zero keeps all of them.
  void set_keep(std::size_t keep);
  std::size_t keep() const;

  // set_language is the language the pilot hears, an ISO 639-1 code: the
  // folder their own words are kept in.
  void set_language(const std::string &language);

  // record writes one comm_log payload. A line already written — the console
  // delivers at least once — is not written twice. Returns false when the
  // payload is not a line, was overheard, or could not be written.
  bool record(const std::string &payload_json);

  // record_plan takes one flight_plan payload as the plan of the flight that
  // follows. Returns false when it holds no plan.
  bool record_plan(const std::string &payload_json);

  // record_flight writes a flight's times under its last line, and its row in
  // flights.csv. Returns false when either could not be written.
  bool record_flight(const telemetry::FlightRecord &flight);

  const std::string &root() const { return root_; }

private:
  // Writes a line, under the plan when the file does not have it yet.
  bool append(const std::string &dir, const std::string &file, const std::string &line);
  bool needs_plan(const std::string &path);
  void prune(const std::string &dir) const;

  std::string root_;
  mutable std::mutex mutex_;
  std::string callsign_;
  std::string language_ = "en";
  std::string plan_;  // the filed plan as it is written; empty without one
  // The plan each file was last seen to have.
  std::unordered_map<std::string, std::string> headed_;
  std::size_t keep_ = kDefaultKeep;
  std::unordered_set<std::string> written_;
  std::deque<std::string> written_order_;
};

// logbook_file_name is "<callsign>-<date>.log" with anything a file system
// would refuse taken out of the callsign; "flight" when there is none.
std::string logbook_file_name(const std::string &callsign, const std::string &date);

}  // namespace zoal_atc::gui

#endif  // ZOAL_ATC_GUI_LOGBOOK_HPP
