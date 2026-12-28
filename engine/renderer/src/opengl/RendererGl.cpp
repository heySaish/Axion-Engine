#if defined(__ANDROID__)

#include <cmath>
#include <memory>

#include <GLES3/gl3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/matrix.hpp>

#include "GlErrors.h"
#include "axion/core/Log.h"
#include "axion/math/Math.h"
#include "axion/renderer/Renderer.h"
#include "axion/renderer/opengl/GlContext.h"
#include "axion/renderer/opengl/Mesh.h"
#include "axion/renderer/opengl/OpenGlRenderer.h"
#include "axion/renderer/opengl/Shader.h"

namespace axion::renderer {
namespace {

const char* kLitVertexSource = R"GLSL(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
uniform mat4 uModel;
uniform mat4 uNormalMatrix;
uniform mat4 uViewProj;
out vec3 vColor;
out vec3 vNormal;
void main() {
  vNormal = mat3(uNormalMatrix) * aNormal;
  vColor = aColor;
  gl_Position = uViewProj * uModel * vec4(aPosition, 1.0);
}
)GLSL";

const char* kLitFragmentSource = R"GLSL(#version 300 es
precision mediump float;
in vec3 vColor;
in vec3 vNormal;
out vec4 outColor;
void main() {
  vec3 n = normalize(vNormal);
  vec3 lightDir = normalize(vec3(-0.4, 0.8, 0.35));
  float diffuse = max(dot(n, lightDir), 0.0);
  vec3 color = vColor * (0.35 + 0.75 * diffuse);
  outColor = vec4(color, 1.0);
}
)GLSL";

bool MatrixIsFinite(const math::Mat4& matrix) {
  for (int column = 0; column < 4; ++column) {
    for (int row = 0; row < 4; ++row) {
      if (!std::isfinite(matrix[column][row])) return false;
    }
  }
  return true;
}

}  // namespace

namespace opengl {

// ---------------------------------------------------------------- backend

OpenGlRenderer::OpenGlRenderer() = default;

OpenGlRenderer::~OpenGlRenderer() { Shutdown(); }

bool OpenGlRenderer::Initialize(ANativeWindow* window) {
  if (initialized_) {
    AXION_LOG_ERROR("Renderer", "backend Initialize while already initialized");
    return false;
  }
  if (!context_.Initialize(window)) {
    return false;
  }
  if (!shader_.Compile(kLitVertexSource, kLitFragmentSource)) {
    Shutdown();
    return false;
  }
  glEnable(GL_DEPTH_TEST);
  if (!CheckGlError("OpenGlRenderer::Initialize")) {
    Shutdown();
    return false;
  }
  initialized_ = true;
  AXION_LOG_INFO("Renderer", "backend initialized (lit material ready)");
  return true;
}

void OpenGlRenderer::Shutdown() {
  if (!initialized_) return;
  // Shader must die while the context is current, before EGL teardown
  // (facade releases mesh GPU buffers before calling this).
  shader_.Release();
  context_.Shutdown();
  initialized_ = false;
}

bool OpenGlRenderer::IsCurrent() const { return context_.IsCurrent(); }

bool OpenGlRenderer::BeginFrame(const Camera& camera,
                                const RendererConfig& config, int width,
                                int height) {
  if (!initialized_ || !context_.IsCurrent()) {
    AXION_LOG_ERROR("Renderer", "BeginFrame while backend uninitialized");
    return false;
  }
  const float aspect = static_cast<float>(width) / static_cast<float>(height);
  viewProjection_ = camera.ProjectionMatrix(aspect) * camera.ViewMatrix();
  glViewport(0, 0, width, height);
  glClearColor(config.clearColor.red, config.clearColor.green,
               config.clearColor.blue, config.clearColor.alpha);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  return CheckGlError("OpenGlRenderer::BeginFrame");
}

bool OpenGlRenderer::SubmitMesh(const opengl::Mesh& mesh,
                                const math::Mat4& worldMatrix) {
  if (!initialized_ || !context_.IsCurrent() || !shader_.IsValid() ||
      !mesh.IsValid()) {
    AXION_LOG_ERROR("Renderer", "SubmitMesh while backend/mesh invalid");
    return false;
  }
  shader_.Use();
  if (!shader_.SetMat4("uModel", worldMatrix)) return false;
  if (!shader_.SetMat4("uViewProj", viewProjection_)) return false;
  const math::Mat4 normalMatrix =
      glm::transpose(glm::inverse(worldMatrix));
  if (!shader_.SetMat4("uNormalMatrix", normalMatrix)) return false;
  mesh.Draw();
  return CheckGlError("OpenGlRenderer::SubmitMesh");
}

bool OpenGlRenderer::SwapBuffers() {
  if (!initialized_ || !context_.IsCurrent()) {
    AXION_LOG_ERROR("Renderer", "SwapBuffers while backend uninitialized");
    return false;
  }
  if (!eglSwapBuffers(context_.Display(), context_.Surface())) {
    AXION_LOG_ERROR("Renderer", "eglSwapBuffers failed: eglError 0x%x",
                    eglGetError());
    return false;
  }
  return true;
}

}  // namespace opengl

// ----------------------------------------------------------------- facade

bool Renderer::UploadMeshEntry(MeshEntry& entry) {
  if (backend_ == nullptr || !backend_->IsInitialized()) {
    AXION_LOG_ERROR("Renderer", "mesh upload with no initialized backend");
    return false;
  }
  entry.gpu = std::make_unique<opengl::Mesh>();
  if (!entry.gpu->Upload(entry.cpu.vertices, entry.cpu.indices)) {
    entry.gpu.reset();
    return false;
  }
  return true;
}

void Renderer::ReleaseMeshEntry(MeshEntry& entry) {
  if (entry.gpu) {
    entry.gpu->Release();
    entry.gpu.reset();
  }
}

bool Renderer::Initialize(ANativeWindow* window, int width, int height,
                          const RendererConfig& config) {
  if (initialized_) {
    AXION_LOG_ERROR("Renderer", "Initialize called while already initialized");
    return false;
  }
  if (!Configure(config)) return false;
  if (width <= 0 || height <= 0) {
    AXION_LOG_ERROR("Renderer", "Initialize with invalid size %dx%d", width,
                    height);
    return false;
  }
  if (window == nullptr) {
    AXION_LOG_ERROR("Renderer", "Initialize with a null ANativeWindow");
    return false;
  }

  backend_ = std::make_unique<opengl::OpenGlRenderer>();
  if (!backend_->Initialize(window)) {
    backend_.reset();
    return false;
  }

  // (Re-)upload every registered mesh from retained CPU data. This is the
  // context-loss recovery path: Shutdown released only GPU buffers.
  for (auto& slot : meshSlots_) {
    if (slot.has_value() && !UploadMeshEntry(*slot)) {
      AXION_LOG_ERROR("Renderer", "mesh re-upload failed during Initialize");
      Shutdown();
      return false;
    }
  }

  width_ = width;
  height_ = height;
  initialized_ = true;
  beginFailureLogged_ = false;
  submitFailureLogged_ = false;
  AXION_LOG_INFO("Renderer", "initialized %dx%d clear=(%g,%g,%g,%g) meshes=%zu",
                 width_, height_, config_.clearColor.red,
                 config_.clearColor.green, config_.clearColor.blue,
                 config_.clearColor.alpha, meshSlots_.size());
  return true;
}

bool Renderer::Shutdown() {
  if (backend_ == nullptr && !initialized_) {
    return true;  // idempotent: nothing was ever (fully) created
  }
  // Release GPU meshes while the context is still current; CPU data in
  // the registry is retained for re-upload on the next Initialize.
  for (auto& slot : meshSlots_) {
    if (slot.has_value()) ReleaseMeshEntry(*slot);
  }
  if (backend_) {
    backend_->Shutdown();
    backend_.reset();
  }
  initialized_ = false;
  AXION_LOG_INFO("Renderer",
                 "shutdown complete (CPU mesh data retained: %zu slots)",
                 meshSlots_.size());
  return true;
}

bool Renderer::BeginFrame(const Camera& camera) {
  if (!camera.IsValid()) {
    AXION_LOG_ERROR("Renderer", "BeginFrame with invalid camera");
    return false;
  }
  if (!initialized_ || backend_ == nullptr || !backend_->IsInitialized()) {
    if (!beginFailureLogged_) {
      AXION_LOG_ERROR("Renderer", "BeginFrame while uninitialized");
      beginFailureLogged_ = true;
    }
    return false;
  }
  if (width_ <= 0 || height_ <= 0) {
    AXION_LOG_ERROR("Renderer", "BeginFrame with invalid size %dx%d", width_,
                    height_);
    return false;
  }
  return backend_->BeginFrame(camera, config_, width_, height_);
}

bool Renderer::Submit(MeshHandle handle, const math::Mat4& worldMatrix) {
  if (!IsHandleCurrent(handle)) {
    AXION_LOG_ERROR("Renderer", "Submit with stale/invalid handle %u gen=%u",
                    handle.index, handle.generation);
    return false;
  }
  if (!MatrixIsFinite(worldMatrix)) {
    AXION_LOG_ERROR("Renderer", "Submit with non-finite world matrix");
    return false;
  }
  MeshEntry& entry = *meshSlots_[handle.index];
  if (!initialized_ || backend_ == nullptr || entry.gpu == nullptr) {
    if (!submitFailureLogged_) {
      AXION_LOG_ERROR("Renderer",
                      "Submit while uninitialized or mesh not uploaded");
      submitFailureLogged_ = true;
    }
    return false;
  }
  if (!backend_->SubmitMesh(*entry.gpu, worldMatrix)) return false;
  submitFailureLogged_ = false;
  ++stats_.drawCalls;
  stats_.trianglesDrawn += entry.gpu->IndexCount() / 3;
  return true;
}

bool Renderer::SwapBuffers() {
  if (!initialized_ || backend_ == nullptr) {
    AXION_LOG_ERROR("Renderer", "SwapBuffers while uninitialized");
    return false;
  }
  return backend_->SwapBuffers();
}

}  // namespace axion::renderer

#endif  // __ANDROID__
