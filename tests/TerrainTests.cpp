#include <cmath>
#include <cstring>

#include "Terrain.h"
#include "TerrainScene.h"
#include "TestHarness.h"
#include "axion/assets/FileSystem.h"
#include "axion/platform/AndroidApp.h"

using namespace axion::prototype;
using namespace axion::renderer;

TEST_CASE(TerrainHeightIsDeterministicAndFlatAtOrigin) {
  EXPECT_NEAR(TerrainHeight(0.0f, 0.0f), 0.0, 1e-6);
  const float a = TerrainHeight(13.5f, -27.25f);
  const float b = TerrainHeight(13.5f, -27.25f);
  EXPECT_EQ(a, b);
  // Flat pad: inside radius 6 the height is exactly the flattened value 0.
  EXPECT_NEAR(TerrainHeight(3.0f, 4.0f), 0.0, 1e-6);
  // Far from origin the hills are present (height function is not constant).
  EXPECT_TRUE(std::abs(TerrainHeight(40.0f, 10.0f)) > 0.01f ||
              std::abs(TerrainHeight(-30.0f, 35.0f)) > 0.01f);
}

TEST_CASE(TerrainMeshShapeAndVertexData) {
  const float size = 20.0f;
  const int segments = 4;
  const MeshData mesh = BuildTerrainMesh(size, segments);
  EXPECT_TRUE(mesh.IsValid());
  EXPECT_EQ(mesh.vertices.size(), 25u);        // (4+1)^2
  EXPECT_EQ(mesh.indices.size(), 96u);         // 4*4 cells * 6 indices
  for (const Vertex& v : mesh.vertices) {
    // Single source of truth: vertex Y sampled from TerrainHeight itself.
    EXPECT_NEAR(v.position.y, TerrainHeight(v.position.x, v.position.z), 1e-6);
    EXPECT_NEAR(glm::length(v.normal), 1.0, 1e-5);
    EXPECT_TRUE(v.normal.y > 0.0f);
    EXPECT_TRUE(v.color.x >= 0.0f && v.color.x <= 1.0f);
    EXPECT_TRUE(v.color.y >= 0.0f && v.color.y <= 1.0f);
    EXPECT_TRUE(v.color.z >= 0.0f && v.color.z <= 1.0f);
  }
  // Corner positions span the requested extent.
  EXPECT_NEAR(mesh.vertices.front().position.x, -10.0, 1e-6);
  EXPECT_NEAR(mesh.vertices.front().position.z, -10.0, 1e-6);
  EXPECT_NEAR(mesh.vertices.back().position.x, 10.0, 1e-6);
  EXPECT_NEAR(mesh.vertices.back().position.z, 10.0, 1e-6);
}

TEST_CASE(TerrainMeshIsDeterministicBitwise) {
  const MeshData a = BuildTerrainMesh(120.0f, 8);
  const MeshData b = BuildTerrainMesh(120.0f, 8);
  EXPECT_EQ(a.vertices.size(), b.vertices.size());
  EXPECT_EQ(a.indices.size(), b.indices.size());
  EXPECT_TRUE(std::memcmp(a.vertices.data(), b.vertices.data(),
                          a.vertices.size() * sizeof(Vertex)) == 0);
  EXPECT_TRUE(std::memcmp(a.indices.data(), b.indices.data(),
                          a.indices.size() * sizeof(std::uint32_t)) == 0);
}

TEST_CASE(TerrainMeshRejectsBadRequests) {
  EXPECT_FALSE(BuildTerrainMesh(0.0f, 4).IsValid());
  EXPECT_FALSE(BuildTerrainMesh(-5.0f, 4).IsValid());
  EXPECT_FALSE(BuildTerrainMesh(20.0f, 0).IsValid());
}

TEST_CASE(TerrainSceneCreatesMeshAndOrbitsCamera) {
  axion::input::InputState input;
  Renderer renderer;
  axion::assets::StdFileSystem fs(".");
  axion::assets::AssetManager assets(fs);
  Camera camera;
  axion::platform::HostContext ctx{input, renderer, assets, camera};

  TerrainScene scene;
  EXPECT_TRUE(scene.OnCreate(ctx));
  EXPECT_TRUE(scene.TerrainHandle().IsValid());
  EXPECT_TRUE(renderer.IsMeshValid(scene.TerrainHandle()));
  EXPECT_TRUE(camera.IsValid());
  const axion::math::Vec3 initialPosition = camera.position;
  const float initialAzimuth = scene.AzimuthRadians();

  // Simulate one drag frame through the real input path.
  input.BeginFrame();
  input.OnTouchEvent(axion::input::TouchEvent{0, axion::input::TouchPhase::Down,
                                              {100, 100}, 0.0});
  input.BeginFrame();
  input.OnTouchEvent(axion::input::TouchEvent{0, axion::input::TouchPhase::Move,
                                              {180, 100}, 0.016});
  scene.OnUpdate(ctx, axion::core::FrameTime{0.016f, 0.016, 1});
  EXPECT_TRUE(std::abs(scene.AzimuthRadians() - initialAzimuth) > 0.1f);
  EXPECT_TRUE(glm::length(camera.position - initialPosition) > 0.01f);
  EXPECT_TRUE(camera.IsValid());

  scene.OnDestroy(ctx);
  EXPECT_FALSE(renderer.IsMeshValid(scene.TerrainHandle()));
  EXPECT_FALSE(scene.TerrainHandle().IsValid());
}

TEST_CASE(TerrainSceneElevationIsClamped) {
  axion::input::InputState input;
  Renderer renderer;
  axion::assets::StdFileSystem fs(".");
  axion::assets::AssetManager assets(fs);
  Camera camera;
  axion::platform::HostContext ctx{input, renderer, assets, camera};
  TerrainScene scene;
  EXPECT_TRUE(scene.OnCreate(ctx));

  input.BeginFrame();
  input.OnTouchEvent(axion::input::TouchEvent{0, axion::input::TouchPhase::Down,
                                              {0, 0}, 0.0});
  input.BeginFrame();
  // Huge upward drag would push elevation past the max clamp.
  input.OnTouchEvent(axion::input::TouchEvent{0, axion::input::TouchPhase::Move,
                                              {0, -100000}, 0.016});
  scene.OnUpdate(ctx, axion::core::FrameTime{0.016f, 0.016, 1});
  EXPECT_NEAR(scene.ElevationRadians(), 1.35, 1e-6);
  EXPECT_TRUE(camera.IsValid());
  scene.OnDestroy(ctx);
}
