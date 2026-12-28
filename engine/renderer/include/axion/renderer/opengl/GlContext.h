#pragma once

#if defined(__ANDROID__)

#include <EGL/egl.h>
#include <android/native_window.h>

namespace axion::renderer::opengl {

// RAII owner of one EGL display/config/context/window-surface triple.
// Initialize() makes the context current on the calling thread; Shutdown()
// releases the current context first, then surface/context/display, and is
// idempotent. Non-movable: the platform owns exactly one instance.
class GlContext {
 public:
  GlContext();
  ~GlContext();

  GlContext(const GlContext&) = delete;
  GlContext& operator=(const GlContext&) = delete;
  GlContext(GlContext&&) = delete;
  GlContext& operator=(GlContext&&) = delete;

  bool Initialize(ANativeWindow* window);
  void Shutdown();

  bool IsInitialized() const { return initialized_; }
  bool IsCurrent() const;
  EGLDisplay Display() const { return display_; }
  EGLContext Context() const { return context_; }
  EGLSurface Surface() const { return surface_; }

 private:
  bool Fail(const char* step);

  EGLDisplay display_ = EGL_NO_DISPLAY;
  EGLConfig config_ = nullptr;
  EGLContext context_ = EGL_NO_CONTEXT;
  EGLSurface surface_ = EGL_NO_SURFACE;
  bool initialized_ = false;
};

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
