#include <cmath>

#include "TestHarness.h"
#include "axion/math/Math.h"
#include "axion/math/Transform.h"

using namespace axion::math;

TEST_CASE(TransformIdentityLeavesPointUnchanged) {
  const Transform identity = Transform::Identity();
  const Vec3 result = identity.TransformPoint(Vec3(1, 2, 3));
  EXPECT_NEAR(result.x, 1.0, 1e-6);
  EXPECT_NEAR(result.y, 2.0, 1e-6);
  EXPECT_NEAR(result.z, 3.0, 1e-6);
}

TEST_CASE(TransformAppliesTranslationScaleAndRotation) {
  Transform moved = Transform::FromTranslation(Vec3(10, 0, 0));
  EXPECT_NEAR(moved.TransformPoint(Vec3(1, 2, 3)).x, 11.0, 1e-6);

  Transform scaled;
  scaled.scale = Vec3(2, 3, 4);
  const Vec3 scaledPoint = scaled.TransformPoint(Vec3(1, 1, 1));
  EXPECT_NEAR(scaledPoint.x, 2.0, 1e-6);
  EXPECT_NEAR(scaledPoint.y, 3.0, 1e-6);
  EXPECT_NEAR(scaledPoint.z, 4.0, 1e-6);

  // Rotate +90 degrees about Z maps +X to +Y (right-handed).
  Transform rotated = Transform::FromEulerDegrees(Vec3(0, 0, 90));
  const Vec3 rotatedPoint = rotated.TransformPoint(Vec3(1, 0, 0));
  EXPECT_NEAR(rotatedPoint.x, 0.0, 1e-5);
  EXPECT_NEAR(rotatedPoint.y, 1.0, 1e-5);

  Transform axis = Transform::FromAxisAngle(Vec3(0, 0, 2), kPi / 2.0f);
  const Vec3 axisPoint = axis.TransformPoint(Vec3(1, 0, 0));
  EXPECT_NEAR(axisPoint.y, 1.0, 1e-5);
}

TEST_CASE(TransformMatrixColumnThreeIsTranslation) {
  Transform transform = Transform::FromTranslation(Vec3(4, 5, 6));
  const Mat4 matrix = transform.Matrix();
  EXPECT_NEAR(matrix[3][0], 4.0, 1e-6);
  EXPECT_NEAR(matrix[3][1], 5.0, 1e-6);
  EXPECT_NEAR(matrix[3][2], 6.0, 1e-6);
  EXPECT_NEAR(matrix[3][3], 1.0, 1e-6);
}

TEST_CASE(PerspectiveMatrixIsWellFormed) {
  const Mat4 projection = Perspective(DegreesToRadians(60.0f), 2.0f, 0.1f, 100.0f);
  // Near plane center maps to NDC z=-1, far plane center to z=+1.
  const Vec4 nearPoint = projection * Vec4(0, 0, -0.1f, 1.0f);
  EXPECT_NEAR(nearPoint.z / nearPoint.w, -1.0, 1e-4);
  const Vec4 farPoint = projection * Vec4(0, 0, -100.0f, 1.0f);
  EXPECT_NEAR(farPoint.z / farPoint.w, 1.0, 1e-3);
}
