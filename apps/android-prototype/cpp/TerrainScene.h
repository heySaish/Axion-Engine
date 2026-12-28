#pragma once

#include "axion/core/Time.h"
#include "axion/math/Math.h"
#include "axion/platform/AndroidApp.h"
#include "axion/renderer/Renderer.h"
#include "Vehicle.h"

namespace axion::prototype {

// S1+S2 terrain scene (game code, not engine). Owns mesh handles and
// orbit-camera state; the platform host owns the objects those refer to.
// Explicit-submit rendering: the host calls OnRender between
// BeginFrame/EndFrame, and this scene submits terrain + static vehicle.
class TerrainScene {
 public:
  bool OnCreate(platform::HostContext& ctx);
  void OnUpdate(platform::HostContext& ctx, const core::FrameTime& frame);
  void OnRender(platform::HostContext& ctx);
  void OnDestroy(platform::HostContext& ctx);

  renderer::MeshHandle TerrainHandle() const { return terrainHandle_; }
  renderer::MeshHandle VehicleBodyHandle() const { return vehicleBodyHandle_; }
  renderer::MeshHandle VehicleCabinHandle() const { return vehicleCabinHandle_; }
  renderer::MeshHandle VehicleWheelHandle() const { return vehicleWheelHandle_; }
  const VehiclePlacement& VehiclePlacementValue() const { return vehiclePlacement_; }
  float AzimuthRadians() const { return azimuthRadians_; }
  float ElevationRadians() const { return elevationRadians_; }

 private:
  void UpdateCamera(platform::HostContext& ctx) const;

  renderer::MeshHandle terrainHandle_ = renderer::kInvalidMeshHandle;
  renderer::MeshHandle vehicleBodyHandle_ = renderer::kInvalidMeshHandle;
  renderer::MeshHandle vehicleCabinHandle_ = renderer::kInvalidMeshHandle;
  renderer::MeshHandle vehicleWheelHandle_ = renderer::kInvalidMeshHandle;
  VehiclePlacement vehiclePlacement_{};
  float azimuthRadians_ = 0.7f;
  float elevationRadians_ = 0.55f;
  float radiusMeters_ = 42.0f;
};

}  // namespace axion::prototype
