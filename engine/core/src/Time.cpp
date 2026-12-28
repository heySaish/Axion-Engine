#include "axion/core/Time.h"

#include <chrono>
#include <cmath>

#include "axion/core/Log.h"

namespace axion::core {

double FrameTimer::SteadyClockSeconds() {
  using namespace std::chrono;
  return duration_cast<duration<double>>(steady_clock::now().time_since_epoch())
      .count();
}

FrameTimer::FrameTimer(ClockFn clock) : FrameTimer(std::move(clock), 0.1f) {}

FrameTimer::FrameTimer(ClockFn clock, float maxDeltaSeconds)
    : clock_(clock ? std::move(clock) : ClockFn(&SteadyClockSeconds)),
      maxDeltaSeconds_(maxDeltaSeconds) {
  if (!std::isfinite(maxDeltaSeconds_) || maxDeltaSeconds_ <= 0.0f) {
    AXION_LOG_ERROR("Time", "invalid maxDeltaSeconds %f; using 0.1", maxDeltaSeconds_);
    maxDeltaSeconds_ = 0.1f;
  }
  Reset();
}

FrameTime FrameTimer::Tick() { return TickWithNow(clock_()); }

FrameTime FrameTimer::TickWithNow(double nowSeconds) {
  FrameTime frame;
  if (!started_) {
    startSeconds_ = nowSeconds;
    lastSeconds_ = nowSeconds;
    started_ = true;
    frame.deltaSeconds = 0.0f;
  } else {
    double rawDelta = nowSeconds - lastSeconds_;
    if (rawDelta < 0.0) {
      AXION_LOG_WARN("Time", "clock moved backwards by %f s; treating delta as 0",
                     rawDelta);
      rawDelta = 0.0;
    }
    lastSeconds_ = nowSeconds;
    const double clamped = rawDelta > static_cast<double>(maxDeltaSeconds_)
                               ? static_cast<double>(maxDeltaSeconds_)
                               : rawDelta;
    frame.deltaSeconds = static_cast<float>(clamped);
  }
  frame.elapsedSeconds = nowSeconds - startSeconds_;
  frame.frameIndex = frameIndex_++;
  return frame;
}

void FrameTimer::Reset() {
  startSeconds_ = 0.0;
  lastSeconds_ = 0.0;
  frameIndex_ = 0;
  started_ = false;
  if (clock_) {
    startSeconds_ = clock_();
    lastSeconds_ = startSeconds_;
    started_ = true;
  }
}

bool FrameTimer::SetMaxDeltaSeconds(float maxDeltaSeconds) {
  if (!std::isfinite(maxDeltaSeconds) || maxDeltaSeconds <= 0.0f) {
    AXION_LOG_ERROR("Time", "rejected invalid maxDeltaSeconds %f", maxDeltaSeconds);
    return false;
  }
  maxDeltaSeconds_ = maxDeltaSeconds;
  return true;
}

}  // namespace axion::core
