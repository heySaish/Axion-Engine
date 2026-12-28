#pragma once

#include <cstdlib>

#include "axion/core/Log.h"

namespace axion::core {

// Logs the failed expression and aborts. Used by AXION_ASSERT / AXION_VERIFY.
[[noreturn]] inline void AbortWithMessage(const char* file, int line,
                                          const char* expression) {
  LogMessage(LogLevel::Fatal, "Assert",
             "%s:%d: assertion failed: %s", file, line, expression);
  std::abort();
}

}  // namespace axion::core

// Active unless NDEBUG. Do not put required side effects inside the condition.
#ifndef NDEBUG
#define AXION_ASSERT(condition)                                            \
  do {                                                                     \
    if (!(condition)) {                                                    \
      ::axion::core::AbortWithMessage(__FILE__, __LINE__, #condition); \
    }                                                                      \
  } while (0)
#else
#define AXION_ASSERT(condition) ((void)0)
#endif

// Always evaluates the condition; aborts with a log message on failure.
#define AXION_VERIFY(condition)                                            \
  do {                                                                     \
    if (!(condition)) {                                                    \
      ::axion::core::AbortWithMessage(__FILE__, __LINE__, #condition); \
    }                                                                      \
  } while (0)
