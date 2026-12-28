#include <limits>

#include "TestHarness.h"
#include "axion/renderer/Camera.h"

using namespace axion::renderer;
using namespace axion::math;

TEST_CASE(CameraDefaultIsValid) {
  Camera camera;
  EXPECT_TRUE(camera.IsValid());
}

TEST_CASE(CameraViewMatrixLooksDownMinusZ) {
  Camera camera;
  camera.position = {0, 0, 5};
  camera.target = {0, 0, 0};
  camera.up = {0, 1, 0};
  EXPECT_TRUE(camera.IsValid());
  const Mat4 view = camera.ViewMatrix();
  const Vec4 originInView = view * Vec4(0, 0, 0, 1);
  EXPECT_NEAR(originInView.x, 0.0, 1e-5);
  EXPECT_NEAR(originInView.y, 0.0, 1e-5);
  EXPECT_NEAR(originInView.z, -5.0, 1e-5);
  // A point in front of the default camera (toward -Z world) is in front.
  const Vec4 frontInView = view * Vec4(0, 0, 4, 1);
  EXPECT_NEAR(frontInView.z, -1.0, 1e-5);
}

TEST_CASE(CameraProjectionMapsNearAndFar) {
  Camera camera;
  const Mat4 projection = camera.ProjectionMatrix(2.0f);
  const Vec4 nearPoint = projection * Vec4(0, 0, -camera.nearPlane, 1.0f);
  EXPECT_NEAR(nearPoint.z / nearPoint.w, -1.0, 1e-4);
  const Vec4 farPoint = projection * Vec4(0, 0, -camera.farPlane, 1.0f);
  EXPECT_NEAR(farPoint.z / farPoint.w, 1.0, 1e-3);
}

TEST_CASE(CameraRejectsInvalidConfigurations) {
  Camera camera;
  camera.target = camera.position;  // zero view direction
  EXPECT_FALSE(camera.IsValid());
  camera.target = {0, 0, 0};
  camera.up = {0, 0, 1};  // parallel to view direction from default position
  EXPECT_FALSE(camera.IsValid());
  camera.up = {0, 0, 0};
  EXPECT_FALSE(camera.IsValid());
  camera.up = {0, 1, 0};
  camera.fovYRadians = 0.0f;
  EXPECT_FALSE(camera.IsValid());
  camera.fovYRadians = 3.2f;  // > pi
  EXPECT_FALSE(camera.IsValid());
  camera.fovYRadians = DegreesToRadians(45.0f);
  camera.farPlane = camera.nearPlane;
  EXPECT_FALSE(camera.IsValid());
  camera.farPlane = 1000.0f;
  camera.position.x = 1e30f;  // still finite, but target-pos degenerate below
  camera.position = {0, 0, 10};
  camera.position.z = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(camera.IsValid());
}

TEST_CASE(CameraInvalidAspectReturnsIdentity) {
  Camera camera;
  const Mat4 projection = camera.ProjectionMatrix(0.0f);
  EXPECT_NEAR(projection[0][0], 1.0, 1e-6);
  EXPECT_NEAR(projection[1][1], 1.0, 1e-6);
  EXPECT_NEAR(projection[2][2], 1.0, 1e-6);
}
