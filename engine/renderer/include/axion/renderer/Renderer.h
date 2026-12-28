#pragma once

#include <cstdint>
#include <memory>

#if defined(__ANDROID__)
struct ANativeWindow;
namespace axion::renderer::opengl {
class GlContext;
class ShaderProgram;
class Mesh;
}  // namespace axion::renderer::opengl
#endif

namespace axion::renderer {

struct ClearColor {
  float red = 0.0f;
  float green = 0.0f;
  float blue = 0.0f;
  float alpha = 1.0f;

  bool IsValid() const;  // all components finite and within [0, 1]
};

struct RendererConfig {
  ClearColor clearColor{0.02f, 0.03f, 0.05f, 1.0f};
  // Prototype triangle spin. Touch-drag adds to the same accumulator.
  float rotationSpeedRadiansPerSecond = 0.6f;

  bool IsValid() const;
};

struct RenderStats {
  std::uint64_t framesDrawn = 0;
  std::uint64_t drawCalls = 0;
  std::uint64_t trianglesDrawn = 0;
};

// OpenGL ES 3.0 renderer for the M1 prototype pipeline. Owns its EGL context
// and GPU resources (Android only); non-movable so ownership stays with the
// platform loop that drives it. Lifecycle contract:
//   Initialize(window, w, h, config) -> DrawFrame(dt)* -> Shutdown()
// Shutdown() releases GPU objects before the EGL surface, must be called
// while the context is current, and is idempotent. On non-Android builds
// there is no GL backend: Initialize/DrawFrame log an explicit error and
// return false (no fake context). All calls happen on the thread that made
// the context current.
class OpenGlRenderer {
 public:
  OpenGlRenderer();
  ~OpenGlRenderer();

  OpenGlRenderer(const OpenGlRenderer&) = delete;
  OpenGlRenderer& operator=(const OpenGlRenderer&) = delete;
  OpenGlRenderer(OpenGlRenderer&&) = delete;
  OpenGlRenderer& operator=(OpenGlRenderer&&) = delete;

  bool Configure(const RendererConfig& config);  // false keeps the old config
  const RendererConfig& Config() const { return config_; }

#if defined(__ANDROID__)
  bool Initialize(ANativeWindow* window, int width, int height,
                  const RendererConfig& config);
#endif
  // Window-less init exists only to fail loudly: ES needs a surface.
  bool Initialize(int width, int height, const RendererConfig& config);

  bool Shutdown();
  bool Resize(int width, int height);
  bool DrawFrame(float deltaSeconds);
  // Presents the last DrawFrame. Android-only behavior; on host builds it
  // logs an error and returns false, like the other GL entry points.
  bool SwapBuffers();

  void AddRotation(float radians) { rotationRadians_ += radians; }
  float RotationRadians() const { return rotationRadians_; }

  bool IsInitialized() const { return initialized_; }
  int Width() const { return width_; }
  int Height() const { return height_; }
  const RenderStats& Stats() const { return stats_; }

 protected:
  RendererConfig config_{};
  RenderStats stats_{};
  int width_ = 0;
  int height_ = 0;
  float rotationRadians_ = 0.0f;
  bool initialized_ = false;
  bool drawFailureLogged_ = false;

#if defined(__ANDROID__)
  std::unique_ptr<opengl::GlContext> context_;
  std::unique_ptr<opengl::ShaderProgram> shader_;
  std::unique_ptr<opengl::Mesh> mesh_;
  bool viewportDirty_ = true;
#endif
};

}  // namespace axion::renderer
