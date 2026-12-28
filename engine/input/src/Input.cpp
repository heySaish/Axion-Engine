#include "axion/input/Input.h"

#include <algorithm>

namespace axion::input {

void InputState::BeginFrame() {
  touchesPressedThisFrame_.clear();
  touchesReleasedThisFrame_.clear();
  keysPressedThisFrame_.clear();
  keysReleasedThisFrame_.clear();
  // Per-frame motion delta: a held-still pointer must report zero delta in
  // later frames, not replay its last move.
  for (auto& [id, point] : touches_) {
    (void)id;
    point.delta = math::Vec2(0.0f);
  }
}

void InputState::OnTouchEvent(const TouchEvent& event) {
  switch (event.phase) {
    case TouchPhase::Down: {
      TouchPoint point;
      point.pointerId = event.pointerId;
      point.position = event.position;
      point.delta = math::Vec2(0.0f);
      touches_[event.pointerId] = point;
      touchesPressedThisFrame_.insert(event.pointerId);
      touchesReleasedThisFrame_.erase(event.pointerId);
      break;
    }
    case TouchPhase::Move: {
      auto it = touches_.find(event.pointerId);
      if (it == touches_.end()) {
        // Move without a preceding Down (focus/surface race): treat as Down.
        OnTouchEvent(TouchEvent{event.pointerId, TouchPhase::Down,
                                event.position, event.timeSeconds});
        break;
      }
      it->second.delta = event.position - it->second.position;
      it->second.position = event.position;
      break;
    }
    case TouchPhase::Up:
    case TouchPhase::Cancel: {
      touches_.erase(event.pointerId);
      touchesReleasedThisFrame_.insert(event.pointerId);
      break;
    }
  }
}

void InputState::OnKeyEvent(const KeyEvent& event) {
  if (event.key == Key::Unknown) return;
  if (event.down) {
    if (keysDown_.insert(event.key).second) {
      keysPressedThisFrame_.insert(event.key);
      keysReleasedThisFrame_.erase(event.key);
    }
  } else {
    keysDown_.erase(event.key);
    keysReleasedThisFrame_.insert(event.key);
  }
}

bool InputState::IsTouchDown(std::int32_t pointerId) const {
  return touches_.find(pointerId) != touches_.end();
}

bool InputState::WasTouchPressed(std::int32_t pointerId) const {
  return touchesPressedThisFrame_.count(pointerId) != 0;
}

bool InputState::WasTouchReleased(std::int32_t pointerId) const {
  return touchesReleasedThisFrame_.count(pointerId) != 0;
}

std::vector<TouchPoint> InputState::ActiveTouches() const {
  std::vector<TouchPoint> active;
  active.reserve(touches_.size());
  for (const auto& [id, point] : touches_) {
    (void)id;
    active.push_back(point);
  }
  std::sort(active.begin(), active.end(),
            [](const TouchPoint& a, const TouchPoint& b) {
              return a.pointerId < b.pointerId;
            });
  return active;
}

std::optional<TouchPoint> InputState::GetTouchPoint(std::int32_t pointerId) const {
  const auto it = touches_.find(pointerId);
  if (it == touches_.end()) return std::nullopt;
  return it->second;
}

bool InputState::IsKeyDown(Key key) const { return keysDown_.count(key) != 0; }

bool InputState::WasKeyPressed(Key key) const {
  return keysPressedThisFrame_.count(key) != 0;
}

bool InputState::WasKeyReleased(Key key) const {
  return keysReleasedThisFrame_.count(key) != 0;
}

void InputState::ClearAll() {
  touches_.clear();
  keysDown_.clear();
  BeginFrame();
}

}  // namespace axion::input
