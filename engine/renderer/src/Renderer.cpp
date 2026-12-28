#include "axion/renderer/Renderer.h"

#include <cmath>

#include "axion/core/Log.h"

#if defined(__ANDROID__)
#include "axion/renderer/opengl/GlContext.h"
#include "axion/renderer/opengl/Mesh.h"
#include "axion/renderer/opengl/Shader.h"
#endif

namespace axion::renderer {
namespace {

bool ComponentInRange(float value) {
  return std::isfinite(value) && value >= 0.0f && value <= 1.0f;
}

}  // namespace

bool ClearColor::IsValid() const {
  return ComponentInRange(red) && ComponentInRange(green) &&
         ComponentInRange(blue) && ComponentInRange(alpha);
}

bool RendererConfig::IsValid() const {
  return clearColor.IsValid() &&
         std::isfinite(rotationSpeedRadiansPerSecond);
}

OpenGlRenderer::OpenGlRenderer() = default;

#if !defined(__ANDROID__)
OpenGlRenderer::~OpenGlRenderer() = default;

bool OpenGlRenderer::Shutdown() {
  AXION_LOG_ERROR("Renderer", "Shutdown with no GL backend on this platform");
  return false;
}

bool OpenGlRenderer::DrawFrame(float /*deltaSeconds*/) {
  if (!drawFailureLogged_) {
    AXION_LOG_ERROR("Renderer",
                    "DrawFrame with no GL backend on this platform "
                    "(OpenGL ES backend is Android-only in M1)");
    drawFailureLogged_ = true;
  }
  return false;
}

bool OpenGlRenderer::SwapBuffers() {
  AXION_LOG_ERROR("Renderer", "SwapBuffers with no GL backend on this platform");
  return false;
}
#endif

bool OpenGlRenderer::Configure(const RendererConfig& config) {
  if (!config.IsValid()) {
    AXION_LOG_ERROR("Renderer",
                    "rejected invalid RendererConfig (clear=%f,%f,%f,%f)",
                    config.clearColor.red, config.clearColor.green,
                    config.clearColor.blue, config.clearColor.alpha);
    return false;
  }
  config_ = config;
  return true;
}

bool OpenGlRenderer::Initialize(int /*width*/, int /*height*/,
                                const RendererConfig& /*config*/) {
  AXION_LOG_ERROR("Renderer",
                  "Initialize without a native window is unsupported; "
                  "an EGL window surface is required");
  return false;
}

bool OpenGlRenderer::Resize(int width, int height) {
  if (width <= 0 || height <= 0) {
    AXION_LOG_ERROR("Renderer", "rejected invalid size %dx%d", width, height);
    return false;
  }
  width_ = width;
  height_ = height;
#if defined(__ANDROID__)
  viewportDirty_ = true;
#endif
  AXION_LOG_INFO("Renderer", "surface size %dx%d", width_, height_);
  return true;
}

}  // namespace axion::renderer
