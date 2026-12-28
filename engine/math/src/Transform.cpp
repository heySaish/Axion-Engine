#include "axion/math/Transform.h"

#include <glm/gtc/quaternion.hpp>

namespace axion::math {

Mat4 Transform::Matrix() const {
  Mat4 result = glm::translate(Mat4(1.0f), translation);
  result *= glm::mat4_cast(glm::normalize(rotation));
  result *= glm::scale(Mat4(1.0f), scale);
  return result;
}

Vec3 Transform::TransformPoint(const Vec3& point) const {
  const Vec4 transformed = Matrix() * Vec4(point, 1.0f);
  return Vec3(transformed);
}

Transform Transform::Identity() { return Transform{}; }

Transform Transform::FromTranslation(const Vec3& translationValue) {
  Transform transform;
  transform.translation = translationValue;
  return transform;
}

Transform Transform::FromEulerDegrees(const Vec3& degreesXYZ) {
  Transform transform;
  // glm::quat(vec3) builds from Euler angles in radians (apply X, then Y, then Z).
  transform.rotation =
      glm::quat(glm::radians(degreesXYZ));
  return transform;
}

Transform Transform::FromAxisAngle(const Vec3& axis, float angleRadians) {
  Transform transform;
  const float length = glm::length(axis);
  if (length <= 0.0f) {
    return transform;  // zero axis -> identity rotation; caller logs if needed
  }
  transform.rotation = glm::angleAxis(angleRadians, axis / length);
  return transform;
}

}  // namespace axion::math
