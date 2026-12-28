#if defined(__ANDROID__)

#include "axion/renderer/opengl/Shader.h"

#include <EGL/egl.h>

#include <array>
#include <vector>

#include "GlErrors.h"
#include "axion/core/Log.h"
#include "axion/math/Math.h"

namespace axion::renderer::opengl {
namespace {

std::string ReadInfoLog(GLuint object, bool program) {
  GLint length = 0;
  if (program) {
    glGetProgramiv(object, GL_INFO_LOG_LENGTH, &length);
  } else {
    glGetShaderiv(object, GL_INFO_LOG_LENGTH, &length);
  }
  if (length <= 1) return {};
  std::string log(static_cast<std::size_t>(length), '\0');
  if (program) {
    glGetProgramInfoLog(object, length, nullptr, log.data());
  } else {
    glGetShaderInfoLog(object, length, nullptr, log.data());
  }
  return log;
}

bool CompileStage(GLenum type, const std::string& source, const char* stageName,
                  GLuint& outShader) {
  GLuint shader = glCreateShader(type);
  if (shader == 0) {
    AXION_LOG_ERROR("Shader", "glCreateShader(%s) returned 0", stageName);
    return false;
  }
  const GLchar* src = source.c_str();
  glShaderSource(shader, 1, &src, nullptr);
  glCompileShader(shader);
  GLint compiled = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
  if (compiled == GL_FALSE) {
    AXION_LOG_ERROR("Shader", "%s compile failed:\n%s", stageName,
                    ReadInfoLog(shader, /*program=*/false).c_str());
    glDeleteShader(shader);
    return false;
  }
  outShader = shader;
  return true;
}

}  // namespace

ShaderProgram::ShaderProgram() = default;

ShaderProgram::~ShaderProgram() { Release(); }

bool ShaderProgram::Compile(const std::string& vertexSource,
                            const std::string& fragmentSource) {
  Release();
  GLuint vertex = 0;
  GLuint fragment = 0;
  if (!CompileStage(GL_VERTEX_SHADER, vertexSource, "vertex", vertex)) {
    return false;
  }
  if (!CompileStage(GL_FRAGMENT_SHADER, fragmentSource, "fragment", fragment)) {
    glDeleteShader(vertex);
    return false;
  }
  program_ = glCreateProgram();
  if (program_ == 0) {
    AXION_LOG_ERROR("Shader", "glCreateProgram returned 0");
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return false;
  }
  glAttachShader(program_, vertex);
  glAttachShader(program_, fragment);
  glLinkProgram(program_);
  // Stage objects are no longer needed once linked into the program.
  glDeleteShader(vertex);
  glDeleteShader(fragment);

  GLint linked = GL_FALSE;
  glGetProgramiv(program_, GL_LINK_STATUS, &linked);
  if (linked == GL_FALSE) {
    AXION_LOG_ERROR("Shader", "program link failed:\n%s",
                    ReadInfoLog(program_, /*program=*/true).c_str());
    Release();
    return false;
  }
  AXION_LOG_INFO("Shader", "program linked (handle %u)", program_);
  return CheckGlError("ShaderProgram::Compile");
}

GLint ShaderProgram::FindUniformLocation(const char* name) const {
  const auto it = uniformLocations_.find(name);
  if (it != uniformLocations_.end()) return it->second;
  const GLint location = glGetUniformLocation(program_, name);
  uniformLocations_.emplace(name, location);
  return location;
}

void ShaderProgram::Release() {
  uniformLocations_.clear();
  if (program_ != 0) {
    if (eglGetCurrentContext() != EGL_NO_CONTEXT) {
      glDeleteProgram(program_);
    } else {
      AXION_LOG_WARN("Shader",
                     "Release called with no current GL context; handle %u "
                     "leaked until context destruction",
                     program_);
    }
    program_ = 0;
  }
}

void ShaderProgram::Use() const {
  if (program_ != 0) glUseProgram(program_);
}

bool ShaderProgram::SetMat4(const char* name, const math::Mat4& value) const {
  const GLint location = FindUniformLocation(name);
  if (location < 0) {
    AXION_LOG_ERROR("Shader", "uniform '%s' not found", name);
    return false;
  }
  glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
  return true;
}

bool ShaderProgram::SetVec3(const char* name, const math::Vec3& value) const {
  const GLint location = FindUniformLocation(name);
  if (location < 0) {
    AXION_LOG_ERROR("Shader", "uniform '%s' not found", name);
    return false;
  }
  glUniform3f(location, value.x, value.y, value.z);
  return true;
}

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
