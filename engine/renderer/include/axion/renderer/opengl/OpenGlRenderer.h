#pragma once

#if defined(__ANDROID__)

// INTERNAL backend header — not part of the game-facing SDK surface.
// Game code must use axion/renderer/Renderer.h (facade), Camera.h and
// MeshData.h. This header exists so the facade implementation and the
// platform layer can drive the one Android GL backend.

#include <android/native_window.h>

#include <memory>

#include "axion/math/Math.h"
#include "axion/renderer/Camera.h"
#include "axion/renderer/Renderer.h"
#include "axion/renderer/opengl/GlContext.h"
#include "axion/renderer/opengl/Mesh.h"
#include "axion/renderer/opengl/Shader.h"

namespace axion::renderer::opengl {

// Owns the EGL/GLES context and the built-in lit vertex-color material.
// The facade Renderer owns one instance plus the mesh registry; this
// backend only translates Begin/Submit calls into GL commands and owns
// no mesh data (facade entries own opengl::Mesh objects).
class OpenGlRenderer {
 public:
  OpenGlRenderer();
  ~OpenGlRenderer();

  OpenGlRenderer(const OpenGlRenderer&) = delete;
  OpenGlRenderer& operator=(const OpenGlRenderer&) = delete;
  OpenGlRenderer(OpenGlRenderer&&) = delete;
  OpenGlRenderer& operator=(OpenGlRenderer&&) = delete;

  bool Initialize(ANativeWindow* window);
  void Shutdown();
  bool IsInitialized() const { return initialized_; }
  bool IsCurrent() const;

  // Clears with config.clearColor, sets the viewport, caches the
  // view-projection matrix for subsequent SubmitMesh calls this frame.
  bool BeginFrame(const Camera& camera, const RendererConfig& config, int width,
                  int height);
  bool SubmitMesh(const opengl::Mesh& mesh, const math::Mat4& worldMatrix);
  bool SwapBuffers();

 private:
  GlContext context_;
  ShaderProgram shader_;
  math::Mat4 viewProjection_ = math::Identity();
  bool initialized_ = false;
};

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
