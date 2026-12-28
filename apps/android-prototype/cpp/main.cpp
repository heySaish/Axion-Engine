#include <game-activity/native_app_glue/android_native_app_glue.h>

#include "axion/platform/AndroidApp.h"

// Prototype entry point. All behavior configuration for M1 lives here and in
// AndroidAppConfig; this file must stay a thin adapter (no engine logic).
extern "C" void android_main(android_app* app) {
  axion::platform::AndroidAppConfig config;
  // Configurable background: dark blue-grey clear color for the prototype.
  config.renderer.clearColor = {0.05f, 0.07f, 0.12f, 1.0f};
  config.renderer.rotationSpeedRadiansPerSecond = 0.6f;
  config.assetProbePath = "axion/prototype.txt";

  const int exitCode = axion::platform::RunAndroidPrototype(app, config);
  (void)exitCode;  // GameActivity owns process/activity teardown after return.
}
