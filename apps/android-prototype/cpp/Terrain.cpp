#include "Terrain.h"

#include <algorithm>
#include <cmath>

#include "axion/core/Log.h"
#include "axion/math/Math.h"

namespace axion::prototype {
namespace {

float Smoothstep(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

math::Vec3 ColorForHeight(float height) {
  const math::Vec3 low{0.16f, 0.40f, 0.15f};
  const math::Vec3 mid{0.34f, 0.55f, 0.22f};
  const math::Vec3 high{0.65f, 0.56f, 0.40f};
  const float t = std::clamp((height + 3.0f) / 6.0f, 0.0f, 1.0f);
  if (t < 0.5f) {
    return low + (mid - low) * (t * 2.0f);
  }
  return mid + (high - mid) * ((t - 0.5f) * 2.0f);
}

math::Vec3 NormalForHeight(float x, float z, float sampleStep) {
  const float dx = (TerrainHeight(x + sampleStep, z) -
                    TerrainHeight(x - sampleStep, z)) /
                   (2.0f * sampleStep);
  const float dz = (TerrainHeight(x, z + sampleStep) -
                    TerrainHeight(x, z - sampleStep)) /
                   (2.0f * sampleStep);
  return glm::normalize(math::Vec3(-dx, 1.0f, -dz));
}

}  // namespace

float TerrainHeight(float x, float z) {
  const float hills =
      2.2f * std::sin(x * 0.055f) * std::cos(z * 0.045f) +
      1.1f * std::sin(x * 0.13f + 1.7f) * std::sin(z * 0.11f + 0.6f) +
      0.35f * std::sin(x * 0.5f) * std::cos(z * 0.42f);
  // Flat pad around the origin so later slices can spawn on level ground.
  const float radius = std::sqrt(x * x + z * z);
  const float flat = Smoothstep((radius - 6.0f) / 12.0f);
  return hills * flat;
}

renderer::MeshData BuildTerrainMesh(float sizeMeters, int segmentsPerSide) {
  renderer::MeshData mesh;
  if (!(sizeMeters > 0.0f) || segmentsPerSide < 1) {
    AXION_LOG_ERROR("Terrain", "invalid terrain request size=%f segments=%d",
                    sizeMeters, segmentsPerSide);
    return mesh;
  }
  const int vertsPerSide = segmentsPerSide + 1;
  const float cell = sizeMeters / static_cast<float>(segmentsPerSide);
  const float half = sizeMeters * 0.5f;
  constexpr float kNormalSampleStep = 0.75f;

  mesh.vertices.reserve(static_cast<std::size_t>(vertsPerSide * vertsPerSide));
  for (int row = 0; row < vertsPerSide; ++row) {
    const float z = -half + static_cast<float>(row) * cell;
    for (int col = 0; col < vertsPerSide; ++col) {
      const float x = -half + static_cast<float>(col) * cell;
      const float y = TerrainHeight(x, z);
      renderer::Vertex vertex;
      vertex.position = {x, y, z};
      vertex.normal = NormalForHeight(x, z, kNormalSampleStep);
      vertex.color = ColorForHeight(y);
      mesh.vertices.push_back(vertex);
    }
  }

  mesh.indices.reserve(static_cast<std::size_t>(segmentsPerSide * segmentsPerSide * 6));
  for (int row = 0; row < segmentsPerSide; ++row) {
    for (int col = 0; col < segmentsPerSide; ++col) {
      const auto a = static_cast<std::uint32_t>(row * vertsPerSide + col);
      const auto b = a + 1;
      const auto c = a + static_cast<std::uint32_t>(vertsPerSide);
      const auto d = c + 1;
      mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
    }
  }
  return mesh;
}

}  // namespace axion::prototype
