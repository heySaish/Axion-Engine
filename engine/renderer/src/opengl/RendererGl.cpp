#if defined(__ANDROID__)

#include <array>
#include <cmath>

#include <GLES3/gl3.h>
#include <android/native_window.h>

#include "GlErrors.h"
#include "axion/core/Log.h"
#include "axion/math/Math.h"
#include "axion/renderer/Renderer.h"
#include "axion/renderer/opengl/GlContext.h"
#include "axion/renderer/opengl/Mesh.h"
#include "axion/renderer/opengl/Shader.h"

namespace axion::renderer {
namespace {

const char* kVertexSource = R"GLSL(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aColor;
uniform mat4 uMVP;
out vec3 vColor;
void main() {
  vColor = aColor;
  gl_Position = uMVP * vec4(aPosition, 1.0);
}
)GLSL";

const char* kFragmentSource = R"GLSL(#version 300 es
precision mediump float;
in vec3 vColor;
out vec4 outColor;
void main() {
  outColor = vec4(vColor, 1.0);
}
)GLSL";

}  // namespace

OpenGlRenderer::~OpenGlRenderer() { Shutdown(); }

bool OpenGlRenderer::Initialize(ANativeWindow* window, int width, int height,
                                const RendererConfig& config) {
  if (initialized_) {
    AXION_LOG_ERROR("Renderer", "Initialize called while already initialized");
    return false;
  }
  if (!Configure(config)) return false;
  if (width <= 0 || height <= 0) {
    AXION_LOG_ERROR("Renderer", "Initialize with invalid size %dx%d", width, height);
    return false;
  }
  if (window == nullptr) {
    AXION_LOG_ERROR("Renderer", "Initialize with a null ANativeWindow");
    return false;
  }

  context_ = std::make_unique<opengl::GlContext>();
  if (!context_->Initialize(window)) {
    context_.reset();
    return false;
  }

  shader_ = std::make_unique<opengl::ShaderProgram>();
  if (!shader_->Compile(kVertexSource, kFragmentSource)) {
    Shutdown();
    return false;
  }

  const std::array<opengl::Vertex, 3> vertices = {{
      {math::Vec3(-0.8f, -0.7f, 0.0f), math::Vec3(1.0f, 0.25f, 0.2f)},
      {math::Vec3(0.8f, -0.7f, 0.0f), math::Vec3(0.25f, 1.0f, 0.35f)},
      {math::Vec3(0.0f, 0.85f, 0.0f), math::Vec3(0.3f, 0.4f, 1.0f)},
  }};
  const std::array<std::uint32_t, 3> indices = {0, 1, 2};
  mesh_ = std::make_unique<opengl::Mesh>();
  if (!mesh_->Upload(vertices, indices)) {
    Shutdown();
    return false;
  }

  glEnable(GL_DEPTH_TEST);
  if (!opengl::CheckGlError("OpenGlRenderer::Initialize")) {
    Shutdown();
    return false;
  }

  width_ = width;
  height_ = height;
  viewportDirty_ = true;
  initialized_ = true;
  drawFailureLogged_ = false;
  AXION_LOG_INFO("Renderer", "initialized %dx%d clear=(%g,%g,%g,%g)", width_,
                 height_, config_.clearColor.red, config_.clearColor.green,
                 config_.clearColor.blue, config_.clearColor.alpha);
  return true;
}

bool OpenGlRenderer::Shutdown() {
  if (!initialized_ && context_ == nullptr && shader_ == nullptr &&
      mesh_ == nullptr) {
    return true;  // idempotent: nothing was ever (fully) created
  }
  // GPU objects must die while the context is current, before EGL teardown.
  if (mesh_) {
    mesh_->Release();
    mesh_.reset();
  }
  if (shader_) {
    shader_->Release();
    shader_.reset();
  }
  if (context_) {
    context_->Shutdown();
    context_.reset();
  }
  initialized_ = false;
  AXION_LOG_INFO("Renderer", "shutdown complete");
  return true;
}

bool OpenGlRenderer::DrawFrame(float deltaSeconds) {
  if (!initialized_ || context_ == nullptr || !context_->IsCurrent() ||
      shader_ == nullptr || mesh_ == nullptr) {
    if (!drawFailureLogged_) {
      AXION_LOG_ERROR("Renderer",
                      "DrawFrame while uninitialized or context not current");
      drawFailureLogged_ = true;
    }
    return false;
  }
  const float dt = std::isfinite(deltaSeconds) && deltaSeconds > 0.0f
                       ? deltaSeconds
                       : 0.0f;
  rotationRadians_ += dt * config_.rotationSpeedRadiansPerSecond;

  if (viewportDirty_ || width_ <= 0 || height_ <= 0) {
    glViewport(0, 0, width_, height_);
    viewportDirty_ = false;
  }
  glClearColor(config_.clearColor.red, config_.clearColor.green,
               config_.clearColor.blue, config_.clearColor.alpha);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
  const math::Mat4 projection = math::Perspective(
      math::DegreesToRadians(45.0f), aspect, 0.1f, 100.0f);
  const math::Mat4 model =
      math::Translate(math::Mat4(1.0f), math::Vec3(0.0f, 0.0f, -3.5f)) *
      math::Rotate(math::Mat4(1.0f), rotationRadians_, math::Vec3(0, 0, 1)) *
      math::Scale(math::Mat4(1.0f), math::Vec3(0.9f));
  const math::Mat4 mvp = projection * model;

  shader_->Use();
  if (!shader_->SetMat4("uMVP", mvp)) return false;
  mesh_->Draw();

  ++stats_.framesDrawn;
  ++stats_.drawCalls;
  stats_.trianglesDrawn += mesh_->IndexCount() / 3;
  return opengl::CheckGlError("OpenGlRenderer::DrawFrame");
}

bool OpenGlRenderer::SwapBuffers() {
  if (!initialized_ || context_ == nullptr || !context_->IsCurrent()) {
    AXION_LOG_ERROR("Renderer", "SwapBuffers while uninitialized/not current");
    return false;
  }
  if (!eglSwapBuffers(context_->Display(), context_->Surface())) {
    AXION_LOG_ERROR("Renderer", "eglSwapBuffers failed: eglError 0x%x",
                    eglGetError());
    return false;
  }
  return true;
}

}  // namespace axion::renderer

#endif  // __ANDROID__
