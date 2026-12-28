#pragma once

#include "axion/math/Math.h"

namespace axion::renderer {

// Portable camera value type (no GL/Android dependency, host-testable).
// Owned by game code (typically stored in the platform HostContext and
// mutated per frame, e.g. an orbit or follow camera); the renderer copies
// the computed matrices at BeginFrame and retains nothing. Invalid cameras
// are rejected loudly by IsValid()/BeginFrame — there is no silent fallback
// to a default view.
struct Camera {
  math::Vec3 position{0.0f, 0.0f, 10.0f};
  math::Vec3 target{0.0f, 0.0f, 0.0f};
  math::Vec3 up{0.0f, 1.0f, 0.0f};
  float fovYRadians = 0.7853981853f;  // 45 degrees
  float nearPlane = 0.1f;
  float farPlane = 1000.0f;

  bool IsValid() const;
  math::Mat4 ViewMatrix() const;
  // aspect must be > 0 and finite; invalid aspect logs an error and
  // returns identity (callers such as Renderer::BeginFrame validate the
  // viewport size before calling, so this is unreachable in normal flow).
  math::Mat4 ProjectionMatrix(float aspect) const;
};

}  // namespace axion::renderer
