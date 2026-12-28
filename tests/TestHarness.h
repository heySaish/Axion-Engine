#pragma once

// Minimal dependency-free test harness (rationale in ARCHITECTURE.md).
// Tests self-register via TEST_CASE; main() lives in TestMain.cpp.

#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace axion::test {

struct TestCase {
  const char* name;
  void (*function)();
};

inline std::vector<TestCase>& Registry() {
  static std::vector<TestCase> registry;
  return registry;
}

inline int& FailureCount() {
  static int failures = 0;
  return failures;
}

struct Registrar {
  Registrar(const char* name, void (*function)()) {
    Registry().push_back({name, function});
  }
};

inline int RunAll() {
  int failedTests = 0;
  for (const TestCase& test : Registry()) {
    FailureCount() = 0;
    std::string exception;
    try {
      test.function();
    } catch (const std::exception& e) {
      exception = e.what();
      ++FailureCount();
    } catch (...) {
      exception = "<unknown exception>";
      ++FailureCount();
    }
    if (FailureCount() == 0) {
      std::cout << "[PASS] " << test.name << "\n";
    } else {
      ++failedTests;
      std::cout << "[FAIL] " << test.name << " (" << FailureCount()
                << " failed checks";
      if (!exception.empty()) std::cout << ", exception: " << exception;
      std::cout << ")\n";
    }
  }
  std::cout << Registry().size() << " test(s), " << failedTests << " failed\n";
  return failedTests == 0 ? 0 : 1;
}

}  // namespace axion::test

#define TEST_CASE(name)                                                \
  static void name();                                                  \
  static ::axion::test::Registrar registrar_##name(#name, &name);      \
  static void name()

#define EXPECT_TRUE(condition)                                         \
  do {                                                                 \
    if (!(condition)) {                                                \
      ++::axion::test::FailureCount();                                 \
      std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__            \
                << ": EXPECT_TRUE(" #condition ")\n";                 \
    }                                                                  \
  } while (0)

#define EXPECT_FALSE(condition) EXPECT_TRUE(!(condition))

#define EXPECT_EQ(actual, expected)                                    \
  do {                                                                 \
    const auto axionActual = (actual);                                 \
    const auto axionExpected = (expected);                             \
    if (!(axionActual == axionExpected)) {                             \
      ++::axion::test::FailureCount();                                 \
      std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__            \
                << ": EXPECT_EQ(" #actual ", " #expected ")\n";        \
    }                                                                  \
  } while (0)

#define EXPECT_NEAR(actual, expected, epsilon)                         \
  do {                                                                 \
    const double axionActual = static_cast<double>(actual);            \
    const double axionExpected = static_cast<double>(expected);        \
    if (std::abs(axionActual - axionExpected) > (epsilon)) {           \
      ++::axion::test::FailureCount();                                 \
      std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__            \
                << ": EXPECT_NEAR(" #actual "=" << axionActual         \
                << ", " #expected "=" << axionExpected << ")\n";       \
    }                                                                  \
  } while (0)
