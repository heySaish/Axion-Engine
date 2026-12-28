#pragma once

#if defined(__ANDROID__)

#include <GLES3/gl3.h>
#include <string>
#include <unordered_map>

#include "axion/math/Math.h"

namespace axion::renderer::opengl {

// RAII owner of one linked GLSL ES 3.00 program. Compile() deletes any
// previous program first. Release() (and the destructor) call glDeleteProgram,
// which requires a current GL context. Uniform locations are cached after
// first lookup (including misses, which log an error on every set call) —
// callers should only set uniforms that exist in the shader source.
class ShaderProgram {
 public:
  ShaderProgram();
  ~ShaderProgram();

  ShaderProgram(const ShaderProgram&) = delete;
  ShaderProgram& operator=(const ShaderProgram&) = delete;
  ShaderProgram(ShaderProgram&&) = delete;
  ShaderProgram& operator=(ShaderProgram&&) = delete;

  bool Compile(const std::string& vertexSource, const std::string& fragmentSource);
  void Release();

  bool IsValid() const { return program_ != 0; }
  void Use() const;
  bool SetMat4(const char* name, const math::Mat4& value) const;
  bool SetVec3(const char* name, const math::Vec3& value) const;

 private:
  GLint FindUniformLocation(const char* name) const;

  GLuint program_ = 0;
  mutable std::unordered_map<std::string, GLint> uniformLocations_;
};

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
