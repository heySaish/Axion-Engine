#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "axion/renderer/Camera.h"
#include "axion/renderer/MeshData.h"

#if defined(__ANDROID__)
struct ANativeWindow;
namespace axion::renderer::opengl {
class OpenGlRenderer;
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

  bool IsValid() const;
};

struct RenderStats {
  std::uint64_t framesDrawn = 0;
  std::uint64_t drawCalls = 0;
  std::uint64_t trianglesDrawn = 0;
};

// Generational handle to a mesh registered with Renderer. Copyable by
// value; a handle whose mesh was destroyed (generation mismatch or empty
// slot) is rejected loudly by Submit/DestroyMesh, never dereferenced.
struct MeshHandle {
  std::uint32_t index = UINT32_MAX;
  std::uint32_t generation = 0;

  bool IsValid() const { return index != UINT32_MAX; }
  bool operator==(const MeshHandle&) const = default;
};

inline constexpr MeshHandle kInvalidMeshHandle{};

// Stable renderer-facing API for game code. No OpenGL/EGL types appear in
// this header; the Android backend (opengl::OpenGlRenderer) is internal.
//
// Ownership / lifetime:
//   * CreateMesh(MeshData&&) copies the CPU data into this renderer's
//     registry — the caller may drop its copy immediately.
//   * GPU buffers are created while a GL context is initialized and are
//     released by Shutdown() (Android context loss). CPU data is RETAINED
//     across Shutdown and re-uploaded by the next Initialize, so games do
//     not lose meshes when the surface is recreated.
//   * DestroyMesh releases CPU+GPU data for a handle. Games should destroy
//     handles they own (e.g. from their destroy callback); destroying after
//     context loss is safe (GPU side is already gone).
//   * Per-frame flow: BeginFrame(camera) -> Submit(handle, world)* ->
//     EndFrame() -> SwapBuffers(). Submit outside a frame is an error.
//
// Lifecycle: Initialize(window,w,h,config) -> frames -> Shutdown()
// (idempotent). On non-Android builds there is no GL backend: drawing
// entry points log an explicit error and return false, while the CPU-side
// registry (CreateMesh/DestroyMesh/IsMeshValid) still works so portable
// game logic can be host-tested. All GL calls happen on the thread that
// made the context current.
class Renderer {
 public:
  Renderer();
  ~Renderer();

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;
  Renderer(Renderer&&) = delete;
  Renderer& operator=(Renderer&&) = delete;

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

  // Registers CPU mesh data (copied/moved in). Uploads immediately when a
  // GL context is initialized; otherwise uploads on the next Initialize.
  // Returns kInvalidMeshHandle (and logs) for invalid MeshData.
  MeshHandle CreateMesh(MeshData meshData);
  bool DestroyMesh(MeshHandle handle);
  bool IsMeshValid(MeshHandle handle) const;

  bool BeginFrame(const Camera& camera);
  bool Submit(MeshHandle handle, const math::Mat4& worldMatrix);
  bool EndFrame();  // counts the frame in Stats on success
  bool SwapBuffers();

  bool IsInitialized() const { return initialized_; }
  int Width() const { return width_; }
  int Height() const { return height_; }
  const RenderStats& Stats() const { return stats_; }

 private:
  struct MeshEntry {
    MeshData cpu;
#if defined(__ANDROID__)
    std::unique_ptr<opengl::Mesh> gpu;
#endif
  };

  bool IsHandleCurrent(MeshHandle handle) const;
#if defined(__ANDROID__)
  bool UploadMeshEntry(MeshEntry& entry);
  void ReleaseMeshEntry(MeshEntry& entry);
#endif

  RendererConfig config_{};
  RenderStats stats_{};
  int width_ = 0;
  int height_ = 0;
  bool initialized_ = false;
  bool beginFailureLogged_ = false;
  bool submitFailureLogged_ = false;
  std::vector<std::optional<MeshEntry>> meshSlots_;
  std::vector<std::uint32_t> meshGenerations_;

#if defined(__ANDROID__)
  std::unique_ptr<opengl::OpenGlRenderer> backend_;
#endif
};

}  // namespace axion::renderer
