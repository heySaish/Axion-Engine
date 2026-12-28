#include <limits>

#include "TestHarness.h"
#include "axion/renderer/Camera.h"
#include "axion/renderer/Renderer.h"

using namespace axion::renderer;

namespace {

MeshData MakeTriangle() {
  MeshData mesh;
  mesh.vertices = {
      {{-0.8f, -0.7f, 0.0f}, {0, 0, 1}, {1, 0, 0}},
      {{0.8f, -0.7f, 0.0f}, {0, 0, 1}, {0, 1, 0}},
      {{0.0f, 0.85f, 0.0f}, {0, 0, 1}, {0, 0, 1}},
  };
  mesh.indices = {0, 1, 2};
  return mesh;
}

}  // namespace

TEST_CASE(ClearColorValidation) {
  EXPECT_TRUE((ClearColor{0.0f, 0.5f, 1.0f, 1.0f}).IsValid());
  EXPECT_FALSE((ClearColor{-0.1f, 0.0f, 0.0f, 1.0f}).IsValid());
  EXPECT_FALSE((ClearColor{0.0f, 0.0f, 0.0f, 1.5f}).IsValid());
}

TEST_CASE(RendererConfigureRejectsInvalidConfig) {
  Renderer renderer;
  RendererConfig bad;
  bad.clearColor.red = 2.0f;
  EXPECT_FALSE(renderer.Configure(bad));
  EXPECT_TRUE(renderer.Configure(RendererConfig{}));
  EXPECT_NEAR(renderer.Config().clearColor.alpha, 1.0, 1e-6);
}

TEST_CASE(RendererResizeValidatesSize) {
  Renderer renderer;
  EXPECT_FALSE(renderer.Resize(0, 100));
  EXPECT_FALSE(renderer.Resize(100, -5));
  EXPECT_TRUE(renderer.Resize(640, 480));
  EXPECT_EQ(renderer.Width(), 640);
  EXPECT_EQ(renderer.Height(), 480);
}

TEST_CASE(HostRendererFailsLoudlyWithoutBackend) {
  // On host there is deliberately no GL backend; on Android this test would
  // be meaningless (Initialize without a window must still fail everywhere).
  Renderer renderer;
  EXPECT_FALSE(renderer.Initialize(320, 240, RendererConfig{}));
  EXPECT_FALSE(renderer.BeginFrame(Camera{}));
  EXPECT_FALSE(renderer.SwapBuffers());
  EXPECT_FALSE(renderer.EndFrame());
  const MeshHandle handle = renderer.CreateMesh(MakeTriangle());
  EXPECT_TRUE(handle.IsValid());
  EXPECT_FALSE(renderer.Submit(handle, axion::math::Identity()));
  EXPECT_EQ(renderer.Stats().framesDrawn, 0u);
  EXPECT_EQ(renderer.Stats().drawCalls, 0u);
}

TEST_CASE(MeshDataValidationRejectsBadData) {
  EXPECT_TRUE(MakeTriangle().IsValid());
  MeshData empty;
  EXPECT_FALSE(empty.IsValid());
  MeshData badIndex = MakeTriangle();
  badIndex.indices = {0, 1, 99};
  EXPECT_FALSE(badIndex.IsValid());
  MeshData partialFace = MakeTriangle();
  partialFace.indices = {0, 1};
  EXPECT_FALSE(partialFace.IsValid());
  MeshData zeroNormal = MakeTriangle();
  zeroNormal.vertices[0].normal = {0, 0, 0};
  EXPECT_FALSE(zeroNormal.IsValid());
  MeshData nanVertex = MakeTriangle();
  nanVertex.vertices[1].position.x =
      std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(nanVertex.IsValid());
}

TEST_CASE(MeshRegistryLifecycleAndStaleHandles) {
  Renderer renderer;
  EXPECT_EQ(renderer.CreateMesh(MeshData{}), kInvalidMeshHandle);
  const MeshHandle first = renderer.CreateMesh(MakeTriangle());
  const MeshHandle second = renderer.CreateMesh(MakeTriangle());
  EXPECT_TRUE(first.IsValid());
  EXPECT_TRUE(second.IsValid());
  EXPECT_TRUE(first != second);
  EXPECT_TRUE(renderer.IsMeshValid(first));
  EXPECT_FALSE(renderer.IsMeshValid(kInvalidMeshHandle));

  EXPECT_TRUE(renderer.DestroyMesh(first));
  EXPECT_FALSE(renderer.IsMeshValid(first));      // stale after destroy
  EXPECT_FALSE(renderer.DestroyMesh(first));      // double destroy rejected
  EXPECT_FALSE(renderer.Submit(first, axion::math::Identity()));
  EXPECT_TRUE(renderer.IsMeshValid(second));      // sibling unaffected

  // Slot reuse carries a bumped generation: old copy stays stale.
  const MeshHandle third = renderer.CreateMesh(MakeTriangle());
  EXPECT_TRUE(third.IsValid());
  EXPECT_EQ(third.index, first.index);
  EXPECT_TRUE(third != first);
  EXPECT_FALSE(renderer.DestroyMesh(first));
  EXPECT_TRUE(renderer.DestroyMesh(second));
  EXPECT_TRUE(renderer.DestroyMesh(third));
}
