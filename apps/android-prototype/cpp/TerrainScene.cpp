#include "TerrainScene.h"

#include <algorithm>
#include <cmath>

#include "Terrain.h"
#include "axion/core/Log.h"
#include "axion/math/Math.h"

namespace axion::prototype {
namespace {

constexpr float kMinElevation = 0.12f;
constexpr float kMaxElevation = 1.35f;
constexpr float kTerrainSizeMeters = 120.0f;
constexpr int kTerrainSegments = 48;

}  // namespace

bool TerrainScene::OnCreate(platform::HostContext& ctx) {
  renderer::MeshData terrain = BuildTerrainMesh(kTerrainSizeMeters, kTerrainSegments);
  if (!terrain.IsValid()) {
    AXION_LOG_ERROR("TerrainScene", "generated terrain mesh is invalid");
    return false;
  }
  terrainHandle_ = ctx.renderer.CreateMesh(std::move(terrain));
  if (!terrainHandle_.IsValid()) {
    AXION_LOG_ERROR("TerrainScene", "renderer rejected terrain mesh");
    return false;
  }
  UpdateCamera(ctx);
  AXION_LOG_INFO("TerrainScene", "terrain created handle=%u size=%gm segments=%d",
                 terrainHandle_.index, kTerrainSizeMeters, kTerrainSegments);
  return true;
}

void TerrainScene::OnUpdate(platform::HostContext& ctx,
                            const core::FrameTime& /*frame*/) {
  // Primary-touch drag orbits the camera (same interaction pattern the
  // prototype triangle used, now expressed through public APIs only).
  const std::vector<input::TouchPoint> touches = ctx.input.ActiveTouches();
  if (!touches.empty()) {
    const input::TouchPoint& primary = touches.front();
    azimuthRadians_ += primary.delta.x * 0.005f;
    elevationRadians_ =
        std::clamp(elevationRadians_ - primary.delta.y * 0.004f, kMinElevation,
                   kMaxElevation);
    UpdateCamera(ctx);
  }
  if (ctx.input.WasKeyPressed(input::Key::Back) ||
      ctx.input.WasKeyPressed(input::Key::Escape)) {
    AXION_LOG_INFO("TerrainScene",
                   "BACK/ESCAPE pressed (logged only; Android owns exit)");
  }
}

void TerrainScene::OnRender(platform::HostContext& ctx) {
  if (terrainHandle_.IsValid()) {
    (void)ctx.renderer.Submit(terrainHandle_, math::Identity());
  }
}

void TerrainScene::OnDestroy(platform::HostContext& ctx) {
  if (terrainHandle_.IsValid()) {
    (void)ctx.renderer.DestroyMesh(terrainHandle_);
    terrainHandle_ = renderer::kInvalidMeshHandle;
  }
}

void TerrainScene::UpdateCamera(platform::HostContext& ctx) const {
  const math::Vec3 target{0.0f, 1.0f, 0.0f};
  const float horizontal = radiusMeters_ * std::cos(elevationRadians_);
  ctx.camera.position = target + math::Vec3(horizontal * std::sin(azimuthRadians_),
                                            radiusMeters_ * std::sin(elevationRadians_),
                                            horizontal * std::cos(azimuthRadians_));
  ctx.camera.target = target;
  ctx.camera.up = {0.0f, 1.0f, 0.0f};
}

}  // namespace axion::prototype
