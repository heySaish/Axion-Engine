#pragma once

#include <functional>
#include <string_view>

namespace axion::core {

enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal };

// Sink receives (level, tag, formatted message). The platform installs its
// sink (logcat on Android, stderr elsewhere is the built-in default).
using LogSink = std::function<void(LogLevel, std::string_view, std::string_view)>;

void SetLogSink(LogSink sink);
void LogMessage(LogLevel level, const char* tag, const char* format, ...);

}  // namespace axion::core

#define AXION_LOG_TRACE(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Trace, tag, __VA_ARGS__)
#define AXION_LOG_DEBUG(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Debug, tag, __VA_ARGS__)
#define AXION_LOG_INFO(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Info, tag, __VA_ARGS__)
#define AXION_LOG_WARN(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Warn, tag, __VA_ARGS__)
#define AXION_LOG_ERROR(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Error, tag, __VA_ARGS__)
#define AXION_LOG_FATAL(tag, ...) \
  ::axion::core::LogMessage(::axion::core::LogLevel::Fatal, tag, __VA_ARGS__)
