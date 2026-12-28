#include "axion/core/Log.h"

#include <cstdarg>
#include <cstdio>

namespace axion::core {
namespace {

const char* LevelName(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    case LogLevel::Fatal: return "FATAL";
  }
  return "?";
}

void DefaultSink(LogLevel level, std::string_view tag, std::string_view message) {
  std::fprintf(stderr, "[%s] %.*s: %.*s\n", LevelName(level),
               static_cast<int>(tag.size()), tag.data(),
               static_cast<int>(message.size()), message.data());
}

LogSink& SinkSlot() {
  static LogSink sink = &DefaultSink;
  return sink;
}

}  // namespace

void SetLogSink(LogSink sink) {
  SinkSlot() = sink ? std::move(sink) : LogSink(&DefaultSink);
}

void LogMessage(LogLevel level, const char* tag, const char* format, ...) {
  // Stack buffer: logging must not heap-allocate in the render loop.
  char buffer[1024];
  va_list args;
  va_start(args, format);
  const int written = std::vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  if (written < 0) {
    buffer[0] = '\0';
  } else if (static_cast<std::size_t>(written) >= sizeof(buffer)) {
    buffer[sizeof(buffer) - 1] = '\0';  // truncated, still a valid C string
  }
  SinkSlot()(level, tag ? tag : "", buffer);
}

}  // namespace axion::core
