#include "axion/renderer/MeshData.h"

#include <cmath>

namespace axion::renderer {

bool MeshData::IsValid() const {
  if (vertices.empty() || indices.empty()) return false;
  if (indices.size() % 3 != 0) return false;
  for (const Vertex& vertex : vertices) {
    const math::Vec3 values[3] = {vertex.position, vertex.normal, vertex.color};
    for (const math::Vec3& v : values) {
      if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) {
        return false;
      }
    }
    if (glm::length(vertex.normal) <= 1e-6f) return false;
  }
  for (const std::uint32_t index : indices) {
    if (index >= vertices.size()) return false;
  }
  return true;
}

}  // namespace axion::renderer
