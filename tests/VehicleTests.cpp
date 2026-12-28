#include <cmath>
#include <cstring>

#include "Terrain.h"
#include "TerrainScene.h"
#include "Vehicle.h"
#include "TestHarness.h"
#include "axion/assets/FileSystem.h"
#include "axion/platform/AndroidApp.h"

using namespace axion::prototype;
using namespace axion::renderer;

TEST_CASE(VehicleMeshesAreValid) {
  const VehicleDimensions dims;
  const MeshData body = BuildVehicleBodyMesh(dims);
  const MeshData cabin = BuildVehicleCabinMesh(dims);
  const MeshData wheel = BuildVehicleWheelMesh(dims);

  EXPECT_TRUE(body.IsValid());
  EXPECT_TRUE(cabin.IsValid());
  EXPECT_TRUE(wheel.IsValid());

  // Box meshes: 6 faces * 4 verts = 24, 6 * 2 * 3 = 36 indices.
  EXPECT_EQ(body.vertices.size(), 24u);
  EXPECT_EQ(body.indices.size(), 36u);
  EXPECT_EQ(cabin.vertices.size(), 24u);
  EXPECT_EQ(cabin.indices.size(), 36u);

  // Wheel: 16 segments * 4 tread verts + 16*2*3 cap verts = 160 verts, 16*6 + 16*2*3 = 192 indices.
  EXPECT_EQ(wheel.vertices.size(), 160u);
  EXPECT_EQ(wheel.indices.size(), 192u);
}

TEST_CASE(VehicleMeshVertexDataIsFiniteAndNormalsNormalized) {
  const VehicleDimensions dims;
  const MeshData meshes[] = {BuildVehicleBodyMesh(dims), BuildVehicleCabinMesh(dims),
                             BuildVehicleWheelMesh(dims)};
  for (const MeshData& mesh : meshes) {
    EXPECT_TRUE(mesh.IsValid());
    for (const Vertex& v : mesh.vertices) {
      EXPECT_TRUE(std::isfinite(v.position.x));
      EXPECT_TRUE(std::isfinite(v.position.y));
      EXPECT_TRUE(std::isfinite(v.position.z));
      EXPECT_TRUE(std::isfinite(v.normal.x));
      EXPECT_TRUE(std::isfinite(v.normal.y));
      EXPECT_TRUE(std::isfinite(v.normal.z));
      EXPECT_TRUE(std::isfinite(v.color.x));
      EXPECT_TRUE(std::isfinite(v.color.y));
      EXPECT_TRUE(std::isfinite(v.color.z));
      EXPECT_NEAR(glm::length(v.normal), 1.0, 1e-4);
      EXPECT_TRUE(v.color.x >= 0.0f && v.color.x <= 1.0f);
      EXPECT_TRUE(v.color.y >= 0.0f && v.color.y <= 1.0f);
      EXPECT_TRUE(v.color.z >= 0.0f && v.color.z <= 1.0f);
    }
    for (const std::uint32_t idx : mesh.indices) {
      EXPECT_TRUE(idx < mesh.vertices.size());
    }
  }
}

TEST_CASE(VehicleGeometryIsDeterministicBitwise) {
  const VehicleDimensions dims;
  const MeshData aBody = BuildVehicleBodyMesh(dims);
  const MeshData bBody = BuildVehicleBodyMesh(dims);
  const MeshData aCabin = BuildVehicleCabinMesh(dims);
  const MeshData bCabin = BuildVehicleCabinMesh(dims);
  const MeshData aWheel = BuildVehicleWheelMesh(dims);
  const MeshData bWheel = BuildVehicleWheelMesh(dims);

  EXPECT_EQ(aBody.vertices.size(), bBody.vertices.size());
  EXPECT_TRUE(std::memcmp(aBody.vertices.data(), bBody.vertices.data(),
                          aBody.vertices.size() * sizeof(Vertex)) == 0);
  EXPECT_TRUE(std::memcmp(aBody.indices.data(), bBody.indices.data(),
                          aBody.indices.size() * sizeof(std::uint32_t)) == 0);

  EXPECT_EQ(aCabin.vertices.size(), bCabin.vertices.size());
  EXPECT_TRUE(std::memcmp(aCabin.vertices.data(), bCabin.vertices.data(),
                          aCabin.vertices.size() * sizeof(Vertex)) == 0);

  EXPECT_EQ(aWheel.vertices.size(), bWheel.vertices.size());
  EXPECT_TRUE(std::memcmp(aWheel.vertices.data(), bWheel.vertices.data(),
                          aWheel.vertices.size() * sizeof(Vertex)) == 0);
  EXPECT_TRUE(std::memcmp(aWheel.indices.data(), bWheel.indices.data(),
                          aWheel.indices.size() * sizeof(std::uint32_t)) == 0);
}

TEST_CASE(VehicleWheelCountAndPlacement) {
  const VehicleDimensions dims;
  const VehiclePlacement p = ComputeVehiclePlacement(0.0f, 0.0f, dims);

  // Four distinct wheel positions.
  EXPECT_EQ(static_cast<int>(kVehicleWheelCount), 4);
  // Front wheels are forward of rear wheels.
  EXPECT_TRUE(p.wheelPositions[kWheelFrontLeft].x > p.wheelPositions[kWheelRearLeft].x);
  EXPECT_TRUE(p.wheelPositions[kWheelFrontRight].x > p.wheelPositions[kWheelRearRight].x);
  // Left/right wheels are on opposite sides.
  EXPECT_TRUE(p.wheelPositions[kWheelFrontLeft].z < p.wheelPositions[kWheelFrontRight].z);
  EXPECT_TRUE(p.wheelPositions[kWheelRearLeft].z < p.wheelPositions[kWheelRearRight].z);
  // Symmetric X positions per axle.
  EXPECT_NEAR(p.wheelPositions[kWheelFrontLeft].x, p.wheelPositions[kWheelFrontRight].x, 1e-6);
  EXPECT_NEAR(p.wheelPositions[kWheelRearLeft].x, p.wheelPositions[kWheelRearRight].x, 1e-6);
  // Symmetric Z offsets.
  EXPECT_NEAR(std::abs(p.wheelPositions[kWheelFrontLeft].z - 0.0f),
              std::abs(p.wheelPositions[kWheelFrontRight].z - 0.0f), 1e-6);
  // All four positions are distinct.
  for (int i = 0; i < kVehicleWheelCount; ++i) {
    for (int j = i + 1; j < kVehicleWheelCount; ++j) {
      const float dx = p.wheelPositions[i].x - p.wheelPositions[j].x;
      const float dy = p.wheelPositions[i].y - p.wheelPositions[j].y;
      const float dz = p.wheelPositions[i].z - p.wheelPositions[j].z;
      EXPECT_TRUE(std::sqrt(dx * dx + dy * dy + dz * dz) > 0.1f);
    }
  }
}

TEST_CASE(VehiclePlacementUsesTerrainHeightAndContactsGround) {
  const VehicleDimensions dims;
  const float anchorX = 0.0f;
  const float anchorZ = 0.0f;
  const VehiclePlacement p = ComputeVehiclePlacement(anchorX, anchorZ, dims);

  // Each wheel bottom contacts the terrain at that wheel's XZ location.
  for (int i = 0; i < kVehicleWheelCount; ++i) {
    const float ground =
        TerrainHeight(p.wheelPositions[i].x, p.wheelPositions[i].z);
    const float wheelBottom = p.wheelPositions[i].y - dims.wheelRadius;
    EXPECT_NEAR(wheelBottom, ground, 1e-5);
  }

  // Body and cabin sit above the terrain (no intersection at anchor).
  const float anchorGround = TerrainHeight(anchorX, anchorZ);
  const float bodyBottom = p.bodyPosition.y - dims.bodyHeight * 0.5f;
  const float cabinBottom = p.cabinPosition.y - dims.cabinHeight * 0.5f;
  EXPECT_TRUE(bodyBottom >= anchorGround - 1e-5f);
  EXPECT_TRUE(cabinBottom >= bodyBottom);
}

TEST_CASE(VehiclePlacementIsDeterministic) {
  const VehicleDimensions dims;
  const VehiclePlacement a = ComputeVehiclePlacement(5.0f, -3.0f, dims);
  const VehiclePlacement b = ComputeVehiclePlacement(5.0f, -3.0f, dims);
  EXPECT_NEAR(a.bodyPosition.x, b.bodyPosition.x, 1e-9);
  EXPECT_NEAR(a.bodyPosition.y, b.bodyPosition.y, 1e-9);
  EXPECT_NEAR(a.bodyPosition.z, b.bodyPosition.z, 1e-9);
  EXPECT_NEAR(a.cabinPosition.y, b.cabinPosition.y, 1e-9);
  for (int i = 0; i < kVehicleWheelCount; ++i) {
    EXPECT_NEAR(a.wheelPositions[i].x, b.wheelPositions[i].x, 1e-9);
    EXPECT_NEAR(a.wheelPositions[i].y, b.wheelPositions[i].y, 1e-9);
    EXPECT_NEAR(a.wheelPositions[i].z, b.wheelPositions[i].z, 1e-9);
  }
}

TEST_CASE(TerrainSceneCreatesVehicleMeshesAndDestroysThem) {
  axion::input::InputState input;
  Renderer renderer;
  axion::assets::StdFileSystem fs(".");
  axion::assets::AssetManager assets(fs);
  Camera camera;
  axion::platform::HostContext ctx{input, renderer, assets, camera};

  TerrainScene scene;
  EXPECT_TRUE(scene.OnCreate(ctx));
  EXPECT_TRUE(scene.TerrainHandle().IsValid());
  EXPECT_TRUE(scene.VehicleBodyHandle().IsValid());
  EXPECT_TRUE(scene.VehicleCabinHandle().IsValid());
  EXPECT_TRUE(scene.VehicleWheelHandle().IsValid());
  EXPECT_TRUE(renderer.IsMeshValid(scene.TerrainHandle()));
  EXPECT_TRUE(renderer.IsMeshValid(scene.VehicleBodyHandle()));
  EXPECT_TRUE(renderer.IsMeshValid(scene.VehicleCabinHandle()));
  EXPECT_TRUE(renderer.IsMeshValid(scene.VehicleWheelHandle()));

  // Placement is deterministic and on the terrain.
  const VehiclePlacement& p = scene.VehiclePlacementValue();
  for (int i = 0; i < kVehicleWheelCount; ++i) {
    const float ground = TerrainHeight(p.wheelPositions[i].x, p.wheelPositions[i].z);
    EXPECT_NEAR(p.wheelPositions[i].y - p.wheelRadius, ground, 1e-5);
  }

  scene.OnDestroy(ctx);
  EXPECT_FALSE(scene.TerrainHandle().IsValid());
  EXPECT_FALSE(scene.VehicleBodyHandle().IsValid());
  EXPECT_FALSE(scene.VehicleCabinHandle().IsValid());
  EXPECT_FALSE(scene.VehicleWheelHandle().IsValid());
  EXPECT_FALSE(renderer.IsMeshValid(scene.TerrainHandle()));
  EXPECT_FALSE(renderer.IsMeshValid(scene.VehicleBodyHandle()));
  EXPECT_FALSE(renderer.IsMeshValid(scene.VehicleCabinHandle()));
  EXPECT_FALSE(renderer.IsMeshValid(scene.VehicleWheelHandle()));
}
