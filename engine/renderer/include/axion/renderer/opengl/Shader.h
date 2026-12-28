#pragma once

#if defined(__ANDROID__)

#include <GLES3/gl3.h>
#include <string>

#include "axion/math/Math.h"

namespace axion::renderer::opengl {

// RAII owner of one linked GLSL ES 3.00 program. Compile() deletes any
// previous program first. Release() (and the destructor) call glDeleteProgram,
// which requires a current GL context. Uniform setters log once per missing
// location name is too noisy for M1's single program, so a missing uniform
// is logged at error level every call — callers should only set uniforms
// that exist in the shader source.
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
  GLuint program_ = 0;
};

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
