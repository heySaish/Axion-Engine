#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "axion/math/Math.h"

namespace axion::input {

enum class TouchPhase { Down, Move, Up, Cancel };

struct TouchEvent {
  std::int32_t pointerId = 0;
  TouchPhase phase = TouchPhase::Down;
  math::Vec2 position{0.0f};  // pixels, origin top-left (platform-normalized)
  double timeSeconds = 0.0;
};

struct TouchPoint {
  std::int32_t pointerId = 0;
  math::Vec2 position{0.0f};
  math::Vec2 delta{0.0f};  // movement since the previous event for this pointer
};

// Platform-agnostic key identities. Platform code maps its native codes to
// these; unmapped native keys arrive as Key::Unknown with the raw code kept
// in KeyEvent::platformKeyCode for logging.
enum class Key {
  Unknown,
  Escape,
  Back,
  Enter,
  Space,
  Left,
  Right,
  Up,
  Down,
};

struct KeyEvent {
  Key key = Key::Unknown;
  std::int32_t platformKeyCode = 0;
  bool down = true;
  std::int32_t repeatCount = 0;
};

// Gamepad snapshot storage. Android translation is not wired yet (see
// ARCHITECTURE.md limitations); the type exists so games/tests can hold and
// inject state without platform headers.
struct GamepadState {
  static constexpr std::size_t kAxisCount = 6;     // LX, LY, RX, RY, L2, R2
  static constexpr std::size_t kButtonCount = 16;
  std::array<float, kAxisCount> axes{};
  std::array<bool, kButtonCount> buttons{};
};

// Frame-scoped input state. Call BeginFrame() once per frame, then feed
// events via OnTouchEvent/OnKeyEvent/SetGamepadState. "Pressed/released this
// frame" sets are cleared by BeginFrame(). Touch moves update in place (no
// allocation after a pointer goes down). Not thread-safe: feed on the game
// thread only.
class InputState {
 public:
  void BeginFrame();

  void OnTouchEvent(const TouchEvent& event);
  void OnKeyEvent(const KeyEvent& event);
  void SetGamepadState(const GamepadState& state) { gamepad_ = state; }

  bool IsTouchDown(std::int32_t pointerId) const;
  bool WasTouchPressed(std::int32_t pointerId) const;
  bool WasTouchReleased(std::int32_t pointerId) const;
  std::optional<TouchPoint> GetTouchPoint(std::int32_t pointerId) const;
  // Snapshot of all active touches, sorted by pointerId ascending
  // (deterministic order for game code polling screen zones). Inactive,
  // released, and cancelled pointers are absent. Allocates once per call
  // (bounded by the active pointer count); call once per frame.
  std::vector<TouchPoint> ActiveTouches() const;
  std::size_t ActiveTouchCount() const { return touches_.size(); }

  bool IsKeyDown(Key key) const;
  bool WasKeyPressed(Key key) const;
  bool WasKeyReleased(Key key) const;

  const GamepadState& Gamepad() const { return gamepad_; }

  void ClearAll();  // e.g. on focus loss: drops touches, keys, and frame sets

 private:
  std::unordered_map<std::int32_t, TouchPoint> touches_;
  std::unordered_set<std::int32_t> touchesPressedThisFrame_;
  std::unordered_set<std::int32_t> touchesReleasedThisFrame_;
  std::unordered_set<Key> keysDown_;
  std::unordered_set<Key> keysPressedThisFrame_;
  std::unordered_set<Key> keysReleasedThisFrame_;
  GamepadState gamepad_{};
};

}  // namespace axion::input
