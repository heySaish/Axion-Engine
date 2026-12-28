#if defined(__ANDROID__)

#include "axion/platform/AndroidApp.h"

#include <android/input.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_window.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

#include <cmath>
#include <cstring>
#include <utility>

#include "axion/assets/AssetManager.h"
#include "axion/core/Log.h"
#include "axion/core/Time.h"
#include "axion/input/Input.h"
#include "axion/platform/AndroidAssetFileSystem.h"
#include "axion/renderer/opengl/GlContext.h"

namespace axion::platform {
namespace {

const char* kTag = "AxionPlatform";

void InstallLogcatSink() {
  core::SetLogSink([](core::LogLevel level, std::string_view tag,
                      std::string_view message) {
    const int priority = [&] {
      switch (level) {
        case core::LogLevel::Trace: return ANDROID_LOG_VERBOSE;
        case core::LogLevel::Debug: return ANDROID_LOG_DEBUG;
        case core::LogLevel::Info: return ANDROID_LOG_INFO;
        case core::LogLevel::Warn: return ANDROID_LOG_WARN;
        case core::LogLevel::Error: return ANDROID_LOG_ERROR;
        case core::LogLevel::Fatal: return ANDROID_LOG_ERROR;
      }
      return ANDROID_LOG_INFO;
    }();
    // __android_log_print takes NUL-terminated strings; our messages are
    // stack-formatted C strings, but a sink caller could pass a view with
    // embedded content — copy to a bounded stack buffer to be safe.
    char tagBuffer[64];
    std::snprintf(tagBuffer, sizeof(tagBuffer), "Axion-%.*s",
                  static_cast<int>(tag.size() > 48 ? 48 : tag.size()),
                  tag.data());
    char messageBuffer[1024];
    std::snprintf(messageBuffer, sizeof(messageBuffer), "%.*s",
                  static_cast<int>(message.size()), message.data());
    __android_log_print(priority, tagBuffer, "%s", messageBuffer);
  });
}

input::Key MapAndroidKey(std::int32_t androidKeyCode) {
  switch (androidKeyCode) {
    case AKEYCODE_ESCAPE: return input::Key::Escape;
    case AKEYCODE_BACK: return input::Key::Back;
    case AKEYCODE_ENTER: return input::Key::Enter;
    case AKEYCODE_DPAD_LEFT: return input::Key::Left;
    case AKEYCODE_DPAD_RIGHT: return input::Key::Right;
    case AKEYCODE_DPAD_UP: return input::Key::Up;
    case AKEYCODE_DPAD_DOWN: return input::Key::Down;
    case AKEYCODE_SPACE: return input::Key::Space;
    default: return input::Key::Unknown;
  }
}

struct LoopState {
  // fileSystem is declared before assets: AssetManager borrows it.
  explicit LoopState(AAssetManager* assetManager)
      : fileSystem(assetManager), assets(fileSystem) {}

  renderer::Renderer renderer;
  input::InputState input;
  core::FrameTimer timer;
  GameHostConfig config;
  HostHooks hooks;
  AndroidAssetFileSystem fileSystem;
  assets::AssetManager assets;
  renderer::Camera camera;
  bool animating = false;     // window exists and activity is resumed-visible
  bool resumed = false;
  bool windowReady = false;
  bool initFailed = false;
  bool createFailed = false;  // game OnCreate returned false: drain, never draw
  int exitCode = 0;
};

HostContext MakeHostContext(LoopState& state) {
  return HostContext{state.input, state.renderer, state.assets, state.camera};
}

// One presented frame: BeginFrame -> game onRender (explicit submits) ->
// EndFrame -> Swap. Shared by the main loop and WINDOW_REDRAW_NEEDED.
bool DrawCurrentFrame(LoopState& state) {
  if (state.createFailed || !state.renderer.IsInitialized()) return false;
  if (!state.renderer.BeginFrame(state.camera)) return false;
  if (state.hooks.onRender) {
    HostContext ctx = MakeHostContext(state);
    state.hooks.onRender(ctx);
  }
  if (!state.renderer.EndFrame()) return false;
  return state.renderer.SwapBuffers();
}

int WindowWidth(android_app* app) {
  return app->window ? static_cast<int>(ANativeWindow_getWidth(app->window)) : 0;
}
int WindowHeight(android_app* app) {
  return app->window ? static_cast<int>(ANativeWindow_getHeight(app->window)) : 0;
}

void HandleInitWindow(android_app* app, LoopState& state) {
  const int width = WindowWidth(app);
  const int height = WindowHeight(app);
  AXION_LOG_INFO(kTag, "INIT_WINDOW size=%dx%d", width, height);
  if (!state.renderer.Initialize(app->window, width, height, state.config.renderer)) {
    AXION_LOG_ERROR(kTag, "renderer initialization failed");
    state.initFailed = true;
    state.exitCode = 1;
    state.animating = false;
    return;
  }
  state.windowReady = true;
  state.initFailed = false;
  state.animating = state.resumed;
}

void HandleTermWindow(LoopState& state) {
  AXION_LOG_INFO(kTag, "TERM_WINDOW: releasing GPU resources");
  // Renderer::Shutdown releases GPU buffers only; CPU mesh data is
  // retained in the registry and re-uploaded on the next INIT_WINDOW.
  state.renderer.Shutdown();
  state.animating = false;
  state.windowReady = false;
  state.input.ClearAll();
}

void HandleAppCmd(android_app* app, int32_t cmd) {
  auto* state = static_cast<LoopState*>(app->userData);
  switch (cmd) {
    case APP_CMD_INIT_WINDOW:
      HandleInitWindow(app, *state);
      break;
    case APP_CMD_TERM_WINDOW:
      HandleTermWindow(*state);
      break;
    case APP_CMD_WINDOW_RESIZED: {
      const int width = WindowWidth(app);
      const int height = WindowHeight(app);
      AXION_LOG_INFO(kTag, "WINDOW_RESIZED %dx%d", width, height);
      if (state->renderer.IsInitialized() && width > 0 && height > 0) {
        state->renderer.Resize(width, height);
      }
      break;
    }
    case APP_CMD_WINDOW_REDRAW_NEEDED:
      AXION_LOG_INFO(kTag, "WINDOW_REDRAW_NEEDED");
      (void)DrawCurrentFrame(*state);
      break;
    case APP_CMD_CONTENT_RECT_CHANGED:
      AXION_LOG_INFO(kTag, "CONTENT_RECT_CHANGED rect=(%d,%d)-(%d,%d)",
                     app->contentRect.left, app->contentRect.top,
                     app->contentRect.right, app->contentRect.bottom);
      break;
    case APP_CMD_GAINED_FOCUS:
      AXION_LOG_INFO(kTag, "GAINED_FOCUS");
      break;
    case APP_CMD_LOST_FOCUS:
      AXION_LOG_INFO(kTag, "LOST_FOCUS: clearing input state");
      state->input.ClearAll();
      break;
    case APP_CMD_START:
    case APP_CMD_RESUME:
      AXION_LOG_INFO(kTag, cmd == APP_CMD_START ? "START" : "RESUME");
      state->resumed = true;
      state->animating = state->windowReady && state->renderer.IsInitialized();
      state->timer.Reset();
      break;
    case APP_CMD_PAUSE:
      AXION_LOG_INFO(kTag, "PAUSE");
      state->resumed = false;
      state->animating = false;
      break;
    case APP_CMD_STOP:
      AXION_LOG_INFO(kTag, "STOP");
      state->resumed = false;
      state->animating = false;
      break;
    case APP_CMD_SAVE_STATE:
      AXION_LOG_INFO(kTag, "SAVE_STATE (no state saved in M1)");
      break;
    case APP_CMD_LOW_MEMORY:
      AXION_LOG_WARN(kTag, "LOW_MEMORY");
      break;
    case APP_CMD_CONFIG_CHANGED:
      AXION_LOG_INFO(kTag, "CONFIG_CHANGED");
      break;
    case APP_CMD_DESTROY:
      AXION_LOG_INFO(kTag, "DESTROY");
      break;
    case APP_CMD_WINDOW_INSETS_CHANGED:
      AXION_LOG_INFO(kTag, "WINDOW_INSETS_CHANGED");
      break;
    default:
      AXION_LOG_WARN(kTag, "unknown app cmd %d", cmd);
      break;
  }
}

void TranslateMotionEvent(const GameActivityMotionEvent& event,
                          input::InputState& input) {
  const int actionMasked = event.action & AMOTION_EVENT_ACTION_MASK;
  const auto pointerIndex = static_cast<std::uint32_t>(
      (event.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
      AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
  const double timeSeconds = static_cast<double>(event.eventTime) / 1e9;

  const auto emit = [&](std::uint32_t index, input::TouchPhase phase) {
    if (index >= event.pointerCount ||
        index >= GAMEACTIVITY_MAX_NUM_POINTERS_IN_MOTION_EVENT) {
      return;
    }
    const GameActivityPointerAxes& pointer = event.pointers[index];
    input::TouchEvent touch;
    touch.pointerId = pointer.id;
    touch.phase = phase;
    touch.position = math::Vec2(GameActivityPointerAxes_getX(&pointer),
                                GameActivityPointerAxes_getY(&pointer));
    touch.timeSeconds = timeSeconds;
    input.OnTouchEvent(touch);
  };

  switch (actionMasked) {
    case AMOTION_EVENT_ACTION_DOWN: emit(0, input::TouchPhase::Down); break;
    case AMOTION_EVENT_ACTION_POINTER_DOWN:
      emit(pointerIndex, input::TouchPhase::Down);
      break;
    case AMOTION_EVENT_ACTION_UP: emit(0, input::TouchPhase::Up); break;
    case AMOTION_EVENT_ACTION_POINTER_UP:
      emit(pointerIndex, input::TouchPhase::Up);
      break;
    case AMOTION_EVENT_ACTION_MOVE:
      for (std::uint32_t i = 0; i < event.pointerCount; ++i) {
        emit(i, input::TouchPhase::Move);
      }
      break;
    case AMOTION_EVENT_ACTION_CANCEL:
      for (std::uint32_t i = 0; i < event.pointerCount; ++i) {
        emit(i, input::TouchPhase::Cancel);
      }
      break;
    default:
      break;
  }
}

void ProcessInputBuffer(android_app* app, LoopState& state) {
  android_input_buffer* buffer = android_app_swap_input_buffers(app);
  if (buffer == nullptr) return;
  for (std::uint64_t i = 0; i < buffer->motionEventsCount; ++i) {
    TranslateMotionEvent(buffer->motionEvents[i], state.input);
  }
  for (std::uint64_t i = 0; i < buffer->keyEventsCount; ++i) {
    const GameActivityKeyEvent& keyEvent = buffer->keyEvents[i];
    input::KeyEvent key;
    key.key = MapAndroidKey(keyEvent.keyCode);
    key.platformKeyCode = keyEvent.keyCode;
    key.down = keyEvent.action == AKEY_EVENT_ACTION_DOWN;
    key.repeatCount = keyEvent.repeatCount;
    state.input.OnKeyEvent(key);
  }
  android_app_clear_motion_events(buffer);
  android_app_clear_key_events(buffer);
}

void ProbeAsset(LoopState& state) {
  const std::string& path = state.config.assetProbePath;
  if (path.empty()) return;
  std::string error;
  if (const std::string* text = state.assets.LoadTextCached(path, error)) {
    AXION_LOG_INFO(kTag, "asset '%s' (%zu bytes): %s", path.c_str(), text->size(),
                   text->c_str());
  } else {
    AXION_LOG_WARN(kTag, "asset probe failed for '%s': %s", path.c_str(),
                   error.c_str());
  }
}

}  // namespace

int RunGameHost(android_app* app, const GameHostConfig& config, HostHooks hooks) {
  if (app == nullptr) {
    AXION_LOG_ERROR(kTag, "RunGameHost called with a null android_app");
    return 1;
  }
  InstallLogcatSink();
  AXION_LOG_INFO(kTag, "android_main entered");

  LoopState state(app->activity != nullptr ? app->activity->assetManager : nullptr);
  state.config = config;
  state.hooks = std::move(hooks);
  if (!state.renderer.Configure(config.renderer)) {
    AXION_LOG_ERROR(kTag, "invalid renderer config; exiting with 1");
    return 1;
  }

  ProbeAsset(state);

  HostContext hostContext = MakeHostContext(state);
  if (state.hooks.onCreate && !state.hooks.onCreate(hostContext)) {
    AXION_LOG_ERROR(kTag,
                    "game OnCreate failed; draining lifecycle without drawing");
    state.createFailed = true;
    state.exitCode = 1;
  }

  app->userData = &state;
  app->onAppCmd = &HandleAppCmd;
  app->textInputState = 0;
  // Accept all motion sources so gamepad/controller motion can be mapped
  // later; the glue default would drop non-touchscreen sources.
  android_app_set_motion_event_filter(app, nullptr);

  while (!app->destroyRequested) {
    int events = 0;
    android_poll_source* source = nullptr;
    // Block when not animating (pause/stopped/no window): no busy-wait.
    const int result = ALooper_pollOnce(state.animating ? 0 : -1, nullptr,
                                        &events, reinterpret_cast<void**>(&source));
    if (result >= 0 && source != nullptr) {
      source->process(app, source);
    }
    if (app->destroyRequested) break;

    state.input.BeginFrame();
    ProcessInputBuffer(app, state);

    // Update runs every iteration (the looper blocks while paused, so this
    // does not busy-wait); drawing is gated on the window being live.
    const core::FrameTime frame = state.timer.Tick();
    if (!state.createFailed && state.hooks.onUpdate) {
      state.hooks.onUpdate(hostContext, frame);
    }
    if (state.animating) {
      (void)DrawCurrentFrame(state);
    }
  }

  if (state.hooks.onDestroy) {
    state.hooks.onDestroy(hostContext);
  }
  AXION_LOG_INFO(kTag, "destroy requested; shutting down renderer");
  state.renderer.Shutdown();
  app->userData = nullptr;
  app->onAppCmd = nullptr;
  AXION_LOG_INFO(kTag, "android_main exiting with code %d (frames=%llu)",
                 state.exitCode,
                 static_cast<unsigned long long>(state.renderer.Stats().framesDrawn));
  return state.exitCode;
}

}  // namespace axion::platform

#endif  // __ANDROID__
