#pragma once

#if defined(__ANDROID__)

#include <GLES3/gl3.h>
#include <cstdint>
#include <span>

#include "axion/math/Math.h"
#include "axion/renderer/MeshData.h"

namespace axion::renderer::opengl {

// RAII owner of one VAO + VBO + EBO triple, interleaved layout matching
// axion::renderer::Vertex: location 0 = position, 1 = normal, 2 = color.
// Upload() copies caller data into GPU buffers and releases any previous
// buffers. Release()/destructor require a current context (they warn
// without one). Draw() issues a single glDrawElements call.
class Mesh {
 public:
  Mesh();
  ~Mesh();

  Mesh(const Mesh&) = delete;
  Mesh& operator=(const Mesh&) = delete;
  Mesh(Mesh&&) = delete;
  Mesh& operator=(Mesh&&) = delete;

  bool Upload(std::span<const Vertex> vertices, std::span<const std::uint32_t> indices);
  void Release();
  void Draw() const;

  bool IsValid() const { return vao_ != 0; }
  std::uint32_t IndexCount() const { return indexCount_; }

 private:
  GLuint vao_ = 0;
  GLuint vbo_ = 0;
  GLuint ebo_ = 0;
  std::uint32_t indexCount_ = 0;
};

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
