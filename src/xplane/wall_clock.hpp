#ifndef ZOAL_ATC_XPLANE_WALL_CLOCK_HPP
#define ZOAL_ATC_XPLANE_WALL_CLOCK_HPP

#include <chrono>
#include <cstdint>

namespace zoal_atc::xplane {

// Unix milliseconds: what transmissions and logbook entries are stamped with.
// The sim's own clock (plugin::now_ms) stops in a pause and is not this.
inline std::int64_t wall_clock_ms() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

} // namespace zoal_atc::xplane

#endif
