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

TEST_CASE(GamepadStateRoundTrip) {
  InputState input;
  GamepadState state;
  state.axes[0] = 0.5f;
  state.buttons[3] = true;
  input.SetGamepadState(state);
  EXPECT_NEAR(input.Gamepad().axes[0], 0.5, 1e-6);
  EXPECT_TRUE(input.Gamepad().buttons[3]);
}
