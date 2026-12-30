#ifndef ZOAL_ATC_TESTS_CONSOLE_FRAMES_HPP
#define ZOAL_ATC_TESTS_CONSOLE_FRAMES_HPP

#include <cstdint>
#include <string>

// The frames a console sends the GUI bridge, as the tests of the bridge, the
// panel and the HUD feed them in: an event it pushes, and its answer to a
// request, accepted or refused.

namespace test {

inline std::string gui_event(const std::string &name, const std::string &payload) {
  return R"({"type":"gui_event","event":")" + name + R"(","payload":)" + payload + "}";
}

inline std::string gui_ok(std::uint64_t id, const std::string &payload = "{}") {
  return R"({"type":"gui_response","request_id":)" + std::to_string(id) +
         R"(,"ok":true,"payload":)" + payload + "}";
}

inline std::string gui_refused(std::uint64_t id, const std::string &error) {
  return R"({"type":"gui_response","request_id":)" + std::to_string(id) +
         R"(,"ok":false,"error":")" + error + R"("})";
}

} // namespace test

#endif
