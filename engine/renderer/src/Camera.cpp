#include "axion/renderer/Camera.h"

#include <cmath>

#include "axion/core/Log.h"

namespace axion::renderer {
namespace {

bool FiniteVec3(const math::Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

constexpr float kEpsilon = 1e-6f;

}  // namespace

bool Camera::IsValid() const {
  if (!FiniteVec3(position) || !FiniteVec3(target) || !FiniteVec3(up)) return false;
  if (!std::isfinite(fovYRadians) || !std::isfinite(nearPlane) ||
      !std::isfinite(farPlane)) {
    return false;
  }
  if (fovYRadians <= 0.0f || fovYRadians >= math::kPi) return false;
  if (nearPlane <= 0.0f || farPlane <= nearPlane) return false;
  const math::Vec3 forward = target - position;
  if (glm::length(forward) <= kEpsilon) return false;
  if (glm::length(up) <= kEpsilon) return false;
  // up must not be parallel to the view direction.
  const math::Vec3 upAlongForward = glm::normalize(forward) * glm::dot(up, glm::normalize(forward));
  if (glm::length(up - upAlongForward) <= kEpsilon) return false;
  return true;
}

math::Mat4 Camera::ViewMatrix() const {
  return math::LookAt(position, target, up);
}

math::Mat4 Camera::ProjectionMatrix(float aspect) const {
  if (!std::isfinite(aspect) || aspect <= 0.0f) {
    AXION_LOG_ERROR("Camera", "invalid aspect %f", aspect);
    return math::Identity();
  }
  return math::Perspective(fovYRadians, aspect, nearPlane, farPlane);
}

}  // namespace axion::renderer
