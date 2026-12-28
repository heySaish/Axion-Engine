#pragma once

// Axion math vocabulary. GLM is the implementation (MIT, pinned — see
// THIRD_PARTY.md); these aliases keep GLM types out of most call sites and
// give Axion one place to change the underlying choice. Layout is
// column-major like GLSL/OpenGL: element [column][row], m[3] is translation
// for an affine matrix.

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace axion::math {

using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Mat4 = glm::mat4;
using Quat = glm::quat;

inline constexpr float kPi = 3.14159265358979323846f;

inline float DegreesToRadians(float degrees) { return degrees * (kPi / 180.0f); }

inline Mat4 Identity() { return Mat4(1.0f); }

// Right-handed perspective matching OpenGL clip space (NDC z in [-1, 1]).
inline Mat4 Perspective(float fovYRadians, float aspect, float nearPlane,
                        float farPlane) {
  return glm::perspective(fovYRadians, aspect, nearPlane, farPlane);
}

inline Mat4 Orthographic(float left, float right, float bottom, float top,
                         float nearPlane, float farPlane) {
  return glm::ortho(left, right, bottom, top, nearPlane, farPlane);
}

// Right-handed view matrix looking from `eye` toward `center`.
inline Mat4 LookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
  return glm::lookAt(eye, center, up);
}

inline Mat4 Translate(const Mat4& base, const Vec3& offset) {
  return glm::translate(base, offset);
}

inline Mat4 Rotate(const Mat4& base, float angleRadians, const Vec3& axis) {
  return glm::rotate(base, angleRadians, axis);
}

inline Mat4 Scale(const Mat4& base, const Vec3& scale) {
  return glm::scale(base, scale);
}

}  // namespace axion::math
