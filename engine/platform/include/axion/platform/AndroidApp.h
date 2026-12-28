#pragma once

#if defined(__ANDROID__)

#include <string>

#include "axion/renderer/Renderer.h"

struct android_app;

namespace axion::platform {

struct AndroidAppConfig {
  renderer::RendererConfig renderer;
  // APK asset probed (and logged) once at startup to prove the asset path.
  // Empty disables the probe. Failure is logged, not fatal.
  std::string assetProbePath = "axion/prototype.txt";
};

// Runs the GameActivity event/render loop on the calling (glue) thread until
// the activity is destroyed. Installs the logcat sink first. Returns a
// process-style exit code: 0 on clean destroy, 1 if the renderer could never
// be created (still drains lifecycle commands until destroy so GameActivity
// shutdown stays well-formed). This is the only public platform entry point.
int RunAndroidPrototype(android_app* app, const AndroidAppConfig& config);

}  // namespace axion::platform

#endif  // __ANDROID__
