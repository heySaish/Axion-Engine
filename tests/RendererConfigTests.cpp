#include "TestHarness.h"
#include "axion/renderer/Renderer.h"

using namespace axion::renderer;

TEST_CASE(ClearColorValidation) {
  EXPECT_TRUE((ClearColor{0.0f, 0.5f, 1.0f, 1.0f}).IsValid());
  EXPECT_FALSE((ClearColor{-0.1f, 0.0f, 0.0f, 1.0f}).IsValid());
  EXPECT_FALSE((ClearColor{0.0f, 0.0f, 0.0f, 1.5f}).IsValid());
}

TEST_CASE(RendererConfigureRejectsInvalidConfig) {
  OpenGlRenderer renderer;
  RendererConfig bad;
  bad.clearColor.red = 2.0f;
  EXPECT_FALSE(renderer.Configure(bad));
  EXPECT_TRUE(renderer.Configure(RendererConfig{}));
  EXPECT_NEAR(renderer.Config().clearColor.alpha, 1.0, 1e-6);
}

TEST_CASE(RendererResizeValidatesSize) {
  OpenGlRenderer renderer;
  EXPECT_FALSE(renderer.Resize(0, 100));
  EXPECT_FALSE(renderer.Resize(100, -5));
  EXPECT_TRUE(renderer.Resize(640, 480));
  EXPECT_EQ(renderer.Width(), 640);
  EXPECT_EQ(renderer.Height(), 480);
}

TEST_CASE(HostRendererFailsLoudlyWithoutBackend) {
  // On host there is deliberately no GL backend; on Android this test would
  // be meaningless (Initialize without a window must still fail everywhere).
  OpenGlRenderer renderer;
  EXPECT_FALSE(renderer.Initialize(320, 240, RendererConfig{}));
  EXPECT_FALSE(renderer.DrawFrame(0.016f));
  EXPECT_FALSE(renderer.SwapBuffers());
  EXPECT_EQ(renderer.Stats().framesDrawn, 0u);
}
