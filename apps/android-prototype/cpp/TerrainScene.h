#pragma once

#include "axion/core/Time.h"
#include "axion/platform/AndroidApp.h"
#include "axion/renderer/Renderer.h"

namespace axion::prototype {

// S1 terrain-only test scene (game code, not engine). Owns its mesh
// handle and orbit-camera state; the platform host owns the objects
// those refer to. Explicit-submit rendering: the host calls OnRender
// between BeginFrame/EndFrame, and this scene submits its terrain mesh.
class TerrainScene {
 public:
  bool OnCreate(platform::HostContext& ctx);
  void OnUpdate(platform::HostContext& ctx, const core::FrameTime& frame);
  void OnRender(platform::HostContext& ctx);
  void OnDestroy(platform::HostContext& ctx);

  renderer::MeshHandle TerrainHandle() const { return terrainHandle_; }
  float AzimuthRadians() const { return azimuthRadians_; }
  float ElevationRadians() const { return elevationRadians_; }

 private:
  void UpdateCamera(platform::HostContext& ctx) const;

  renderer::MeshHandle terrainHandle_ = renderer::kInvalidMeshHandle;
  float azimuthRadians_ = 0.7f;
  float elevationRadians_ = 0.55f;
  float radiusMeters_ = 42.0f;
};

}  // namespace axion::prototype
