#ifndef ZOAL_MP_TESTS_TEST_SUPPORT_HPP
#define ZOAL_MP_TESTS_TEST_SUPPORT_HPP

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace test {

// Two ways to fail. require stops the test at once, for a condition nothing
// after it makes sense without. The expect checks count a failure and carry
// on, so one run reports every expectation that is off; main returns
// test::result().

inline void require(bool condition, const std::string &message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    std::exit(1);
  }
}

inline void near(double got, double want, double tolerance, const std::string &message) {
  if (!(std::fabs(got - want) <= tolerance)) {
    std::cerr << "FAIL: " << message << " (got " << got << ", want " << want << " +/- " << tolerance
              << ")\n";
    std::exit(1);
  }
}

inline int g_failures = 0;

inline void expect_true(bool condition, const std::string &label) {
  if (condition) {
    return;
  }
  std::cerr << label << ": expected true\n";
  ++g_failures;
}

inline void expect_eq(const std::string &got, const std::string &want, const std::string &label) {
  if (got == want) {
    return;
  }
  std::cerr << label << ": got [" << got << "], want [" << want << "]\n";
  ++g_failures;
}

inline int result() { return g_failures == 0 ? 0 : 1; }

} // namespace test

#endif // ZOAL_MP_TESTS_TEST_SUPPORT_HPP
