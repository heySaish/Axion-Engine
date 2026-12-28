#if defined(__ANDROID__)

#include "axion/renderer/opengl/Mesh.h"

#include <EGL/egl.h>

#include <cstddef>

#include "GlErrors.h"
#include "axion/core/Log.h"

namespace axion::renderer::opengl {

Mesh::Mesh() = default;

Mesh::~Mesh() { Release(); }

bool Mesh::Upload(std::span<const Vertex> vertices,
                  std::span<const std::uint32_t> indices) {
  Release();
  if (vertices.empty() || indices.empty()) {
    AXION_LOG_ERROR("Mesh", "Upload with empty vertex/index data");
    return false;
  }
  if (eglGetCurrentContext() == EGL_NO_CONTEXT) {
    AXION_LOG_ERROR("Mesh", "Upload requires a current GL context");
    return false;
  }

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glGenBuffers(1, &ebo_);
  if (vao_ == 0 || vbo_ == 0 || ebo_ == 0) {
    AXION_LOG_ERROR("Mesh", "glGen* returned a zero handle");
    Release();
    return false;
  }

  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
               vertices.data(), GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
               indices.data(), GL_STATIC_DRAW);

  const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(offsetof(Vertex, position)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(offsetof(Vertex, normal)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(offsetof(Vertex, color)));
  glBindVertexArray(0);

  indexCount_ = static_cast<std::uint32_t>(indices.size());
  AXION_LOG_INFO("Mesh", "uploaded %zu vertices / %zu indices",
                 vertices.size(), indices.size());
  return CheckGlError("Mesh::Upload");
}

void Mesh::Release() {
  if (eglGetCurrentContext() != EGL_NO_CONTEXT) {
    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (ebo_ != 0) glDeleteBuffers(1, &ebo_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
  } else if (vao_ != 0 || vbo_ != 0 || ebo_ != 0) {
    AXION_LOG_WARN("Mesh",
                   "Release with no current GL context; handles %u/%u/%u leaked "
                   "until context destruction",
                   vao_, vbo_, ebo_);
  }
  vao_ = vbo_ = ebo_ = 0;
  indexCount_ = 0;
}

void Mesh::Draw() const {
  if (vao_ == 0 || indexCount_ == 0) return;
  glBindVertexArray(vao_);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount_), GL_UNSIGNED_INT,
                 nullptr);
  glBindVertexArray(0);
}

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
