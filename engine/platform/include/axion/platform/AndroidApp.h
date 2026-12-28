#pragma once

#include <functional>
#include <string>

#include "axion/assets/AssetManager.h"
#include "axion/core/Time.h"
#include "axion/input/Input.h"
#include "axion/renderer/Camera.h"
#include "axion/renderer/Renderer.h"

struct android_app;

namespace axion::platform {

// Configuration for the Android game host loop.
struct GameHostConfig {
  renderer::RendererConfig renderer;
  // APK asset probed (and logged) once at startup to prove the asset path.
  // Empty disables the probe. Failure is logged, not fatal.
  std::string assetProbePath = "axion/prototype.txt";
};

// Everything game code may touch during callbacks. References point into
// host-owned state that outlives every callback; `camera` is by-value
// storage the game mutates per frame (the renderer copies its matrices at
// BeginFrame). There is deliberately no Scene/renderable registry here in
// S1: games submit meshes explicitly from their render hook.
struct HostContext {
  input::InputState& input;
  renderer::Renderer& renderer;
  assets::AssetManager& assets;
  renderer::Camera& camera;
};

// Game callbacks driven by the host loop. All hooks are optional except
// that a missing/false onCreate means "no game": the loop still drains
// Android lifecycle commands until destroy (well-formed shutdown) but
// never updates or draws. onDestroy runs once at loop exit; the GL
// context may already be gone by then, so it is for CPU-side cleanup
// only (e.g. destroying mesh handles, which is safe without a context).
struct HostHooks {
  std::function<bool(HostContext&)> onCreate;
  std::function<void(HostContext&, const core::FrameTime&)> onUpdate;
  std::function<void(HostContext&)> onRender;
  std::function<void(HostContext&)> onDestroy;
};

}  // namespace axion::platform

#if defined(__ANDROID__)

namespace axion::platform {

// Runs the GameActivity event/render loop on the calling (glue) thread
// until the activity is destroyed. Installs the logcat sink first.
// Returns a process-style exit code: 0 on clean destroy, 1 if the
// renderer/game could never be created (still drains lifecycle commands
// until destroy so GameActivity shutdown stays well-formed).
int RunGameHost(android_app* app, const GameHostConfig& config, HostHooks hooks);

}  // namespace axion::platform

#endif  // __ANDROID__
