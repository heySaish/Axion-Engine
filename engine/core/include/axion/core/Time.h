#pragma once

#include <cstdint>
#include <functional>

namespace axion::core {

struct FrameTime {
  float deltaSeconds = 0.0f;      // clamped to FrameTimer::MaxDeltaSeconds()
  double elapsedSeconds = 0.0;    // unclamped time since timer creation/reset
  std::uint64_t frameIndex = 0;   // 0 on the first Tick() after creation/reset
};

// Monotonic frame timer over an injectable clock (seconds). Tests inject a
// fake clock; production uses std::chrono::steady_clock. Delta is clamped so
// a long pause/backgrounding does not produce one huge simulation step.
class FrameTimer {
 public:
  using ClockFn = std::function<double()>;

  static double SteadyClockSeconds();

  explicit FrameTimer(ClockFn clock = &FrameTimer::SteadyClockSeconds);
  explicit FrameTimer(ClockFn clock, float maxDeltaSeconds);

  FrameTime Tick();
  // Deterministic tick used by tests; also usable by a fixed-step driver.
  FrameTime TickWithNow(double nowSeconds);

  void Reset();
  double NowSeconds() const { return clock_(); }
  float MaxDeltaSeconds() const { return maxDeltaSeconds_; }
  bool SetMaxDeltaSeconds(float maxDeltaSeconds);  // false if <= 0 or non-finite

 private:
  ClockFn clock_;
  float maxDeltaSeconds_ = 0.1f;
  double startSeconds_ = 0.0;
  double lastSeconds_ = 0.0;
  std::uint64_t frameIndex_ = 0;
  bool started_ = false;
};

}  // namespace axion::core
