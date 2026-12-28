#pragma once

#include "axion/math/Math.h"

namespace axion::math {

// Local transform: Matrix() == Translate * Rotate * Scale (scale applied
// first to a point). Rotation is a quaternion. There is deliberately no
// Transform::Compose(parent, child): with non-uniform scale a composed
// TRS is not generally representable, so hierarchy code composes matrices
// (see axion::scene::Entity::UpdateWorldTransforms).
struct Transform {
  Vec3 translation{0.0f};
  Quat rotation{1.0f, 0.0f, 0.0f, 0.0f};  // identity (w, x, y, z)
  Vec3 scale{1.0f};

  Mat4 Matrix() const;
  Vec3 TransformPoint(const Vec3& point) const;

  static Transform Identity();
  static Transform FromTranslation(const Vec3& translation);
  static Transform FromEulerDegrees(const Vec3& degreesXYZ);
  static Transform FromAxisAngle(const Vec3& axis, float angleRadians);
};

}  // namespace axion::math
