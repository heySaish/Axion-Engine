#include <string>
#include <vector>

#include "TestHarness.h"
#include "axion/core/Log.h"
#include "axion/core/Memory.h"
#include "axion/core/Time.h"

using namespace axion::core;

TEST_CASE(LogSinkReceivesFormattedMessage) {
  std::vector<std::string> messages;
  SetLogSink([&](LogLevel level, std::string_view tag, std::string_view message) {
    EXPECT_EQ(level, LogLevel::Info);
    EXPECT_EQ(tag, std::string_view("Test"));
    messages.emplace_back(message);
  });
  AXION_LOG_INFO("Test", "value=%d", 42);
  EXPECT_EQ(messages.size(), 1u);
  if (!messages.empty()) EXPECT_EQ(messages[0], std::string("value=42"));
  SetLogSink(nullptr);  // restore default stderr sink for other tests
}

TEST_CASE(FrameTimerClampsDeltaAndCountsFrames) {
  double now = 100.0;
  FrameTimer timer([&] { return now; }, 0.1f);
  FrameTime first = timer.Tick();
  EXPECT_EQ(first.frameIndex, 0u);
  EXPECT_NEAR(first.deltaSeconds, 0.0, 1e-6);
  now = 100.05;
  FrameTime second = timer.Tick();
  EXPECT_EQ(second.frameIndex, 1u);
  EXPECT_NEAR(second.deltaSeconds, 0.05, 1e-5);
  EXPECT_NEAR(second.elapsedSeconds, 0.05, 1e-9);
  now = 101.0;  // long pause: delta clamps to max, elapsed does not
  FrameTime third = timer.Tick();
  EXPECT_EQ(third.frameIndex, 2u);
  EXPECT_NEAR(third.deltaSeconds, 0.1, 1e-6);
  EXPECT_NEAR(third.elapsedSeconds, 1.0, 1e-9);
  EXPECT_FALSE(timer.SetMaxDeltaSeconds(-1.0f));
  EXPECT_TRUE(timer.SetMaxDeltaSeconds(0.5f));
  EXPECT_NEAR(timer.MaxDeltaSeconds(), 0.5, 1e-6);
}

TEST_CASE(FrameTimerHandlesBackwardsClock) {
  FrameTimer timer([] { return 0.0; });
  (void)timer.TickWithNow(10.0);
  const FrameTime frame = timer.TickWithNow(9.0);
  EXPECT_NEAR(frame.deltaSeconds, 0.0, 1e-6);
}

TEST_CASE(ArenaAllocatesAlignedAndResets) {
  Arena arena(1024);
  EXPECT_FALSE(arena.Empty());
  void* raw = arena.Allocate(24, 8);
  EXPECT_TRUE(raw != nullptr);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(raw) % 8u, 0u);
  EXPECT_EQ(arena.AllocationCount(), 1u);
  float* floats = arena.AllocateArray<float>(4);
  EXPECT_TRUE(floats != nullptr);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(floats) % alignof(float), 0u);
  EXPECT_EQ(arena.AllocationCount(), 2u);
  arena.Reset();
  EXPECT_EQ(arena.UsedBytes(), 0u);
  EXPECT_EQ(arena.AllocationCount(), 0u);
  // Reuse after reset returns the same start address (deterministic reuse).
  void* again = arena.Allocate(24, 8);
  EXPECT_EQ(again, raw);
}

TEST_CASE(ArenaRejectsOverflowBadAlignmentAndZeroSize) {
  Arena arena(64);
  EXPECT_TRUE(arena.Allocate(0) == nullptr);
  EXPECT_TRUE(arena.Allocate(8, 3) == nullptr);  // not power of two
  EXPECT_TRUE(arena.Allocate(65) == nullptr);    // overflow
  EXPECT_TRUE(arena.Allocate(64) != nullptr);
  EXPECT_TRUE(arena.Allocate(1) == nullptr);  // full
  Arena empty(0);
  EXPECT_TRUE(empty.Empty());
  EXPECT_TRUE(empty.Allocate(1) == nullptr);
}
