#include <game-activity/native_app_glue/android_native_app_glue.h>

#include <utility>

#include "TerrainScene.h"
#include "axion/platform/AndroidApp.h"

// S1 entry point: wires the terrain scene into the platform host hooks.
// This file stays a thin adapter (no game logic beyond scene lifetime);
// TerrainScene outlives RunGameHost because it is declared before the call.
extern "C" void android_main(android_app* app) {
  axion::platform::GameHostConfig config;
  config.renderer.clearColor = {0.35f, 0.55f, 0.78f, 1.0f};  // sky tone for terrain
  config.assetProbePath = "axion/prototype.txt";

  axion::prototype::TerrainScene scene;
  axion::platform::HostHooks hooks;
  hooks.onCreate = [&scene](axion::platform::HostContext& ctx) {
    return scene.OnCreate(ctx);
  };
  hooks.onUpdate = [&scene](axion::platform::HostContext& ctx,
                            const axion::core::FrameTime& frame) {
    scene.OnUpdate(ctx, frame);
  };
  hooks.onRender = [&scene](axion::platform::HostContext& ctx) {
    scene.OnRender(ctx);
  };
  hooks.onDestroy = [&scene](axion::platform::HostContext& ctx) {
    scene.OnDestroy(ctx);
  };

  (void)axion::platform::RunGameHost(app, config, std::move(hooks));
}
