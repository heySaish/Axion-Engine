#pragma once

#include <cstdint>

#include "axion/math/Math.h"
#include "axion/renderer/MeshData.h"

namespace axion::prototype {

struct VehicleDimensions {
  float bodyLength = 3.2f;
  float bodyWidth = 1.6f;
  float bodyHeight = 0.55f;
  float cabinLength = 1.4f;
  float cabinWidth = 1.2f;
  float cabinHeight = 0.6f;
  float cabinOffsetX = -0.25f;  // relative to body center, negative = toward rear
  float wheelRadius = 0.36f;
  float wheelWidth = 0.26f;
  float wheelBaseX = 1.05f;   // half-distance between front/rear axle along X
  float wheelTrackZ = 0.82f;  // half-distance between left/right wheels along Z
};

inline constexpr int kVehicleWheelCount = 4;

enum WheelIndex : std::uint32_t {
  kWheelFrontLeft = 0,
  kWheelFrontRight = 1,
  kWheelRearLeft = 2,
  kWheelRearRight = 3,
};

struct VehiclePlacement {
  math::Vec3 bodyPosition{0.0f};
  math::Vec3 cabinPosition{0.0f};
  math::Vec3 wheelPositions[kVehicleWheelCount]{};
  // Local-space wheel centers relative to the vehicle anchor (before ground lift).
  // Useful for tests and future suspension/animation.
  math::Vec3 wheelLocalOffsets[kVehicleWheelCount]{};
  float wheelRadius = 0.0f;
  float wheelWidth = 0.0f;
};

// Builds a colored box mesh centered at the origin with the given half-extents.
// Returns invalid MeshData for non-positive extents.
renderer::MeshData BuildBoxMesh(const math::Vec3& halfExtents,
                                const math::Vec3& color);

// Builds a wheel cylinder centered at the origin. The cylinder axis is along Z
// (wheel width), so the wheel rolls along X. `segments` controls roundness.
renderer::MeshData BuildWheelMesh(float radius, float width, int segments,
                                  const math::Vec3& treadColor,
                                  const math::Vec3& rimColor);

renderer::MeshData BuildVehicleBodyMesh(const VehicleDimensions& dims = {});
renderer::MeshData BuildVehicleCabinMesh(const VehicleDimensions& dims = {});
renderer::MeshData BuildVehicleWheelMesh(const VehicleDimensions& dims = {},
                                         int segments = 16);

// Computes a deterministic vehicle placement anchored at (anchorX, anchorZ).
// Each wheel is positioned so its bottom contacts TerrainHeight(x, z) at that
// wheel's world XZ location. Body/cabin are lifted relative to the mean wheel
// contact height to avoid terrain intersection.
VehiclePlacement ComputeVehiclePlacement(float anchorX, float anchorZ,
                                         const VehicleDimensions& dims = {});

}  // namespace axion::prototype
