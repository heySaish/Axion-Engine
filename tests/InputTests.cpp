#include "TestHarness.h"
#include "axion/input/Input.h"

using namespace axion::input;

TEST_CASE(TouchLifecycleDownMoveUp) {
  InputState input;
  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{7, TouchPhase::Down, {10, 20}, 0.0});
  EXPECT_TRUE(input.IsTouchDown(7));
  EXPECT_TRUE(input.WasTouchPressed(7));
  EXPECT_EQ(input.ActiveTouchCount(), 1u);
  auto point = input.GetTouchPoint(7);
  EXPECT_TRUE(point.has_value());
  if (point) EXPECT_NEAR(point->position.x, 10.0, 1e-6);

  input.BeginFrame();
  EXPECT_FALSE(input.WasTouchPressed(7));
  input.OnTouchEvent(TouchEvent{7, TouchPhase::Move, {13, 24}, 0.016});
  point = input.GetTouchPoint(7);
  EXPECT_TRUE(point.has_value());
  if (point) {
    EXPECT_NEAR(point->delta.x, 3.0, 1e-6);
    EXPECT_NEAR(point->delta.y, 4.0, 1e-6);
  }

  input.BeginFrame();  // held still: delta must not replay the last move
  point = input.GetTouchPoint(7);
  EXPECT_TRUE(point.has_value());
  if (point) EXPECT_NEAR(point->delta.x, 0.0, 1e-6);

  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{7, TouchPhase::Up, {13, 24}, 0.033});
  EXPECT_FALSE(input.IsTouchDown(7));
  EXPECT_TRUE(input.WasTouchReleased(7));
  EXPECT_FALSE(input.GetTouchPoint(7).has_value());
}

TEST_CASE(MoveWithoutDownBecomesDown) {
  InputState input;
  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{3, TouchPhase::Move, {5, 5}, 0.0});
  EXPECT_TRUE(input.IsTouchDown(3));
  EXPECT_TRUE(input.WasTouchPressed(3));
}

TEST_CASE(KeyLifecycleAndUnknownKeys) {
  InputState input;
  input.BeginFrame();
  input.OnKeyEvent(KeyEvent{Key::Escape, 111, true, 0});
  EXPECT_TRUE(input.IsKeyDown(Key::Escape));
  EXPECT_TRUE(input.WasKeyPressed(Key::Escape));
  input.BeginFrame();
  EXPECT_FALSE(input.WasKeyPressed(Key::Escape));
  EXPECT_TRUE(input.IsKeyDown(Key::Escape));
  // Auto-repeat down events do not re-fire "pressed".
  input.OnKeyEvent(KeyEvent{Key::Escape, 111, true, 2});
  EXPECT_FALSE(input.WasKeyPressed(Key::Escape));
  input.OnKeyEvent(KeyEvent{Key::Escape, 111, false, 0});
  EXPECT_FALSE(input.IsKeyDown(Key::Escape));
  EXPECT_TRUE(input.WasKeyReleased(Key::Escape));
  // Unknown keys are ignored, not stored under a colliding identity.
  input.OnKeyEvent(KeyEvent{Key::Unknown, 999, true, 0});
  EXPECT_FALSE(input.IsKeyDown(Key::Unknown));
}

TEST_CASE(ClearAllDropsTouchesAndKeys) {
  InputState input;
  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{1, TouchPhase::Down, {0, 0}, 0.0});
  input.OnKeyEvent(KeyEvent{Key::Space, 62, true, 0});
  input.ClearAll();
  EXPECT_EQ(input.ActiveTouchCount(), 0u);
  EXPECT_FALSE(input.IsKeyDown(Key::Space));
}

TEST_CASE(TouchEnumerationIsSortedAndComplete) {
  InputState input;
  input.BeginFrame();
  // Insert out of order; enumeration must be deterministic (sorted by id).
  input.OnTouchEvent(TouchEvent{9, TouchPhase::Down, {90, 9}, 0.0});
  input.OnTouchEvent(TouchEvent{2, TouchPhase::Down, {20, 2}, 0.0});
  input.OnTouchEvent(TouchEvent{5, TouchPhase::Down, {50, 5}, 0.0});
  std::vector<TouchPoint> active = input.ActiveTouches();
  EXPECT_EQ(active.size(), 3u);
  if (active.size() == 3) {
    EXPECT_EQ(active[0].pointerId, 2);
    EXPECT_EQ(active[1].pointerId, 5);
    EXPECT_EQ(active[2].pointerId, 9);
  }

  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{5, TouchPhase::Move, {55, 7}, 0.016});
  active = input.ActiveTouches();
  EXPECT_EQ(active.size(), 3u);
  if (active.size() == 3) {
    // Only pointer 5 moved; its delta is this frame's motion, others still.
    EXPECT_EQ(active[1].pointerId, 5);
    EXPECT_NEAR(active[1].position.x, 55.0, 1e-6);
    EXPECT_NEAR(active[1].delta.x, 5.0, 1e-6);
    EXPECT_NEAR(active[0].delta.x, 0.0, 1e-6);
    EXPECT_NEAR(active[2].delta.x, 0.0, 1e-6);
  }

  input.BeginFrame();  // held still: enumeration delta must be zero
  active = input.ActiveTouches();
  if (!active.empty()) EXPECT_NEAR(active[1].delta.x, 0.0, 1e-6);
}

TEST_CASE(TouchEnumerationReflectsUpCancelAndSimultaneousPointers) {
  InputState input;
  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{1, TouchPhase::Down, {0, 0}, 0.0});
  input.OnTouchEvent(TouchEvent{2, TouchPhase::Down, {10, 10}, 0.0});
  input.OnTouchEvent(TouchEvent{3, TouchPhase::Down, {20, 20}, 0.0});
  EXPECT_EQ(input.ActiveTouches().size(), 3u);  // simultaneous multi-touch

  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{2, TouchPhase::Up, {10, 10}, 0.016});
  std::vector<TouchPoint> active = input.ActiveTouches();
  EXPECT_EQ(active.size(), 2u);
  if (active.size() == 2) {
    EXPECT_EQ(active[0].pointerId, 1);
    EXPECT_EQ(active[1].pointerId, 3);
  }

  input.BeginFrame();
  input.OnTouchEvent(TouchEvent{3, TouchPhase::Cancel, {20, 20}, 0.032});
  active = input.ActiveTouches();
  EXPECT_EQ(active.size(), 1u);
  if (!active.empty()) EXPECT_EQ(active[0].pointerId, 1);

  input.ClearAll();
  EXPECT_TRUE(input.ActiveTouches().empty());
}

TEST_CASE(GamepadStateRoundTrip) {
  InputState input;
  GamepadState state;
  state.axes[0] = 0.5f;
  state.buttons[3] = true;
  input.SetGamepadState(state);
  EXPECT_NEAR(input.Gamepad().axes[0], 0.5, 1e-6);
  EXPECT_TRUE(input.Gamepad().buttons[3]);
}
