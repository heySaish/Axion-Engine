#if defined(__ANDROID__)

#include "axion/renderer/opengl/GlContext.h"

#include <GLES3/gl3.h>

#include "axion/core/Log.h"

namespace axion::renderer::opengl {
namespace {

bool LogEglStep(const char* step) {
  const EGLint error = eglGetError();
  if (error != EGL_SUCCESS) {
    AXION_LOG_ERROR("EGL", "%s failed: eglError 0x%x", step, error);
    return false;
  }
  return true;
}

}  // namespace

GlContext::GlContext() = default;

GlContext::~GlContext() { Shutdown(); }

bool GlContext::Fail(const char* step) {
  LogEglStep(step);
  Shutdown();
  return false;
}

bool GlContext::Initialize(ANativeWindow* window) {
  if (initialized_) {
    AXION_LOG_ERROR("EGL", "GlContext already initialized");
    return false;
  }
  if (window == nullptr) {
    AXION_LOG_ERROR("EGL", "cannot create window surface from a null window");
    return false;
  }

  display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display_ == EGL_NO_DISPLAY) return Fail("eglGetDisplay");
  if (!eglInitialize(display_, nullptr, nullptr)) return Fail("eglInitialize");
  if (!eglBindAPI(EGL_OPENGL_ES_API)) return Fail("eglBindAPI");

  const EGLint configAttribs[] = {
      EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
      EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
      EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
      EGL_NONE,
  };
  EGLConfig configs[1];
  EGLint configCount = 0;
  if (!eglChooseConfig(display_, configAttribs, configs, 1, &configCount) ||
      configCount < 1) {
    return Fail("eglChooseConfig (no ES3 RGBA8/depth24/stencil8 config)");
  }
  config_ = configs[0];

  const EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
  context_ = eglCreateContext(display_, config_, EGL_NO_CONTEXT, contextAttribs);
  if (context_ == EGL_NO_CONTEXT) return Fail("eglCreateContext (ES3)");

  surface_ = eglCreateWindowSurface(display_, config_, window, nullptr);
  if (surface_ == EGL_NO_SURFACE) return Fail("eglCreateWindowSurface");

  if (!eglMakeCurrent(display_, surface_, surface_, context_)) {
    return Fail("eglMakeCurrent");
  }
  initialized_ = true;

  const GLubyte* version = glGetString(GL_VERSION);
  const GLubyte* renderer = glGetString(GL_RENDERER);
  AXION_LOG_INFO("EGL", "context ready: GL_VERSION=%s GL_RENDERER=%s",
                 version ? reinterpret_cast<const char*>(version) : "<null>",
                 renderer ? reinterpret_cast<const char*>(renderer) : "<null>");
  return true;
}

bool GlContext::IsCurrent() const {
  return initialized_ && eglGetCurrentContext() == context_ &&
         eglGetCurrentDisplay() == display_;
}

void GlContext::Shutdown() {
  if (display_ == EGL_NO_DISPLAY && context_ == EGL_NO_CONTEXT &&
      surface_ == EGL_NO_SURFACE) {
    initialized_ = false;
    return;
  }
  if (eglGetCurrentContext() == context_) {
    eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  }
  if (surface_ != EGL_NO_SURFACE) {
    eglDestroySurface(display_, surface_);
    surface_ = EGL_NO_SURFACE;
  }
  if (context_ != EGL_NO_CONTEXT) {
    eglDestroyContext(display_, context_);
    context_ = EGL_NO_CONTEXT;
  }
  if (display_ != EGL_NO_DISPLAY) {
    eglTerminate(display_);
    display_ = EGL_NO_DISPLAY;
  }
  config_ = nullptr;
  initialized_ = false;
  AXION_LOG_INFO("EGL", "context released");
}

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
