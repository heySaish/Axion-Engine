#include "Vehicle.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "Terrain.h"
#include "axion/core/Log.h"

namespace axion::prototype {
namespace {

void PushQuad(renderer::MeshData& mesh, const math::Vec3& a, const math::Vec3& b,
              const math::Vec3& c, const math::Vec3& d, const math::Vec3& normal,
              const math::Vec3& color) {
  const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
  renderer::Vertex v;
  v.normal = normal;
  v.color = color;
  v.position = a;
  mesh.vertices.push_back(v);
  v.position = b;
  mesh.vertices.push_back(v);
  v.position = c;
  mesh.vertices.push_back(v);
  v.position = d;
  mesh.vertices.push_back(v);
  mesh.indices.insert(mesh.indices.end(),
                      {base, base + 1, base + 2, base, base + 2, base + 3});
}

bool IsFinitePositive(float v) { return std::isfinite(v) && v > 0.0f; }

}  // namespace

renderer::MeshData BuildBoxMesh(const math::Vec3& halfExtents,
                                const math::Vec3& color) {
  renderer::MeshData mesh;
  if (!(IsFinitePositive(halfExtents.x) && IsFinitePositive(halfExtents.y) &&
        IsFinitePositive(halfExtents.z))) {
    AXION_LOG_ERROR("Vehicle", "BuildBoxMesh rejected non-positive extents");
    return mesh;
  }
  if (!std::isfinite(color.x) || !std::isfinite(color.y) || !std::isfinite(color.z)) {
    AXION_LOG_ERROR("Vehicle", "BuildBoxMesh rejected non-finite color");
    return mesh;
  }

  const float hx = halfExtents.x;
  const float hy = halfExtents.y;
  const float hz = halfExtents.z;

  // +X (front)
  PushQuad(mesh, {hx, -hy, -hz}, {hx, hy, -hz}, {hx, hy, hz}, {hx, -hy, hz},
           {1.0f, 0.0f, 0.0f}, color);
  // -X (back)
  PushQuad(mesh, {-hx, -hy, hz}, {-hx, hy, hz}, {-hx, hy, -hz}, {-hx, -hy, -hz},
           {-1.0f, 0.0f, 0.0f}, color);
  // +Y (top)
  PushQuad(mesh, {-hx, hy, -hz}, {-hx, hy, hz}, {hx, hy, hz}, {hx, hy, -hz},
           {0.0f, 1.0f, 0.0f}, color);
  // -Y (bottom)
  PushQuad(mesh, {-hx, -hy, hz}, {-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, -hy, hz},
           {0.0f, -1.0f, 0.0f}, color);
  // +Z (right side)
  PushQuad(mesh, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz}, {-hx, -hy, hz},
           {0.0f, 0.0f, 1.0f}, color);
  // -Z (left side)
  PushQuad(mesh, {-hx, -hy, -hz}, {-hx, hy, -hz}, {hx, hy, -hz}, {hx, -hy, -hz},
           {0.0f, 0.0f, -1.0f}, color);

  return mesh;
}

renderer::MeshData BuildWheelMesh(float radius, float width, int segments,
                                  const math::Vec3& treadColor,
                                  const math::Vec3& rimColor) {
  renderer::MeshData mesh;
  if (!(IsFinitePositive(radius) && IsFinitePositive(width)) || segments < 8) {
    AXION_LOG_ERROR("Vehicle", "BuildWheelMesh rejected invalid params");
    return mesh;
  }

  const float halfW = width * 0.5f;
  const float twoPi = 2.0f * math::kPi;
  // Tread: quad strip around the cylinder.
  for (int i = 0; i < segments; ++i) {
    const float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * twoPi;
    const float a1 =
        (static_cast<float>(i + 1) / static_cast<float>(segments)) * twoPi;
    const float c0 = std::cos(a0);
    const float s0 = std::sin(a0);
    const float c1 = std::cos(a1);
    const float s1 = std::sin(a1);
    // Point on circle in XY, extruded along Z.
    const math::Vec3 p0n{c0 * radius, s0 * radius, -halfW};
    const math::Vec3 p0p{c0 * radius, s0 * radius, halfW};
    const math::Vec3 p1n{c1 * radius, s1 * radius, -halfW};
    const math::Vec3 p1p{c1 * radius, s1 * radius, halfW};
    // Outward normal (radial, no Z component).
    const math::Vec3 n0{c0, s0, 0.0f};
    const math::Vec3 n1{c1, s1, 0.0f};
    // Quad as two triangles with per-vertex normals for smooth-ish tread.
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    renderer::Vertex v;
    v.color = treadColor;
    v.position = p0n; v.normal = n0; mesh.vertices.push_back(v);
    v.position = p1n; v.normal = n1; mesh.vertices.push_back(v);
    v.position = p1p; v.normal = n1; mesh.vertices.push_back(v);
    v.position = p0p; v.normal = n0; mesh.vertices.push_back(v);
    mesh.indices.insert(mesh.indices.end(),
                        {base, base + 1, base + 2, base, base + 2, base + 3});
  }

  // Rim caps (flat shaded).
  for (int side = 0; side < 2; ++side) {
    const float z = (side == 0) ? halfW : -halfW;
    const math::Vec3 normal = (side == 0) ? math::Vec3{0.0f, 0.0f, 1.0f}
                                           : math::Vec3{0.0f, 0.0f, -1.0f};
    for (int i = 0; i < segments; ++i) {
      const float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * twoPi;
      const float a1 =
          (static_cast<float>(i + 1) / static_cast<float>(segments)) * twoPi;
      const math::Vec3 center{0.0f, 0.0f, z};
      const math::Vec3 p0{std::cos(a0) * radius, std::sin(a0) * radius, z};
      const math::Vec3 p1{std::cos(a1) * radius, std::sin(a1) * radius, z};
      const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
      renderer::Vertex v;
      v.color = rimColor;
      v.normal = normal;
      // Wind so the visible face points outward.
      if (side == 0) {
        v.position = center; mesh.vertices.push_back(v);
        v.position = p0;     mesh.vertices.push_back(v);
        v.position = p1;     mesh.vertices.push_back(v);
      } else {
        v.position = center; mesh.vertices.push_back(v);
        v.position = p1;     mesh.vertices.push_back(v);
        v.position = p0;     mesh.vertices.push_back(v);
      }
      mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2});
    }
  }

  return mesh;
}

renderer::MeshData BuildVehicleBodyMesh(const VehicleDimensions& dims) {
  return BuildBoxMesh({dims.bodyLength * 0.5f, dims.bodyHeight * 0.5f,
                       dims.bodyWidth * 0.5f},
                      {0.78f, 0.18f, 0.12f});
}

renderer::MeshData BuildVehicleCabinMesh(const VehicleDimensions& dims) {
  return BuildBoxMesh({dims.cabinLength * 0.5f, dims.cabinHeight * 0.5f,
                       dims.cabinWidth * 0.5f},
                      {0.20f, 0.35f, 0.55f});
}

renderer::MeshData BuildVehicleWheelMesh(const VehicleDimensions& dims,
                                         int segments) {
  return BuildWheelMesh(dims.wheelRadius, dims.wheelWidth, segments,
                        {0.12f, 0.12f, 0.12f}, {0.55f, 0.55f, 0.58f});
}

VehiclePlacement ComputeVehiclePlacement(float anchorX, float anchorZ,
                                         const VehicleDimensions& dims) {
  VehiclePlacement placement;
  placement.wheelRadius = dims.wheelRadius;
  placement.wheelWidth = dims.wheelWidth;

  const float xOff[4] = {dims.wheelBaseX, dims.wheelBaseX, -dims.wheelBaseX,
                         -dims.wheelBaseX};
  const float zOff[4] = {-dims.wheelTrackZ, dims.wheelTrackZ, -dims.wheelTrackZ,
                         dims.wheelTrackZ};

  // Sample terrain under wheels and body footprint to avoid intersection.
  float maxGround = TerrainHeight(anchorX, anchorZ);
  const float hx = dims.bodyLength * 0.5f;
  const float hz = dims.bodyWidth * 0.5f;
  const float footprintSamples[5][2] = {
      {anchorX + hx, anchorZ + hz}, {anchorX + hx, anchorZ - hz},
      {anchorX - hx, anchorZ + hz}, {anchorX - hx, anchorZ - hz},
      {anchorX, anchorZ}};
  for (const auto& s : footprintSamples) {
    maxGround = std::max(maxGround, TerrainHeight(s[0], s[1]));
  }

  for (int i = 0; i < kVehicleWheelCount; ++i) {
    const float wx = anchorX + xOff[i];
    const float wz = anchorZ + zOff[i];
    const float ground = TerrainHeight(wx, wz);
    maxGround = std::max(maxGround, ground);
    placement.wheelLocalOffsets[i] = {xOff[i], 0.0f, zOff[i]};
    // Wheel bottom contacts terrain at its own location.
    placement.wheelPositions[i] = {wx, ground + dims.wheelRadius, wz};
  }

  // Place body above the highest sampled ground point under the vehicle.
  // The 0.55 factor leaves a small visible gap/clearance above wheel tops' lower arc.
  const float bodyBottom = maxGround + dims.wheelRadius * 0.55f;
  placement.bodyPosition = {anchorX, bodyBottom + dims.bodyHeight * 0.5f, anchorZ};
  const float bodyTop = bodyBottom + dims.bodyHeight;
  placement.cabinPosition = {anchorX + dims.cabinOffsetX,
                             bodyTop + dims.cabinHeight * 0.5f, anchorZ};

  return placement;
}

}  // namespace axion::prototype
