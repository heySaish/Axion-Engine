#pragma once

#include <cstdint>
#include <vector>

#include "axion/math/Math.h"

namespace axion::renderer {

// Portable CPU-side mesh source data. This is the data games build (e.g. a
// procedural terrain grid) and hand to Renderer::CreateMesh, which copies
// it into its registry. Retaining the CPU copy inside the renderer is what
// makes GPU recreation after Android GL context loss possible: Shutdown
// releases only the GPU buffers, Initialize re-uploads from MeshData.
//
// Interleaved vertex layout, matching the default lit material:
// location 0 = position, 1 = normal, 2 = color.
struct Vertex {
  math::Vec3 position{0.0f};
  math::Vec3 normal{0.0f, 1.0f, 0.0f};
  math::Vec3 color{1.0f};
};

struct MeshData {
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;  // triangle list, 3 indices per face

  // Non-empty, every value finite, normals non-zero, indices in range,
  // index count a multiple of 3. Colors are checked finite only (HDR ok).
  bool IsValid() const;
};

}  // namespace axion::renderer
