#include "axion/renderer/Renderer.h"

#include <cmath>
#include <utility>

#include "axion/core/Log.h"

#if defined(__ANDROID__)
#include "axion/renderer/opengl/Mesh.h"
#include "axion/renderer/opengl/OpenGlRenderer.h"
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

bool RendererConfig::IsValid() const { return clearColor.IsValid(); }

Renderer::Renderer() = default;

Renderer::~Renderer() {
#if defined(__ANDROID__)
  (void)Shutdown();
#endif
  // Host: only CPU registry data is held; member destruction frees it.
}

bool Renderer::Configure(const RendererConfig& config) {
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

bool Renderer::Initialize(int /*width*/, int /*height*/,
                          const RendererConfig& /*config*/) {
  AXION_LOG_ERROR("Renderer",
                  "Initialize without a native window is unsupported; "
                  "an EGL window surface is required");
  return false;
}

bool Renderer::Resize(int width, int height) {
  if (width <= 0 || height <= 0) {
    AXION_LOG_ERROR("Renderer", "rejected invalid size %dx%d", width, height);
    return false;
  }
  width_ = width;
  height_ = height;
  AXION_LOG_INFO("Renderer", "surface size %dx%d", width_, height_);
  return true;
}

bool Renderer::IsHandleCurrent(MeshHandle handle) const {
  return handle.IsValid() && handle.index < meshSlots_.size() &&
         meshSlots_[handle.index].has_value() &&
         handle.index < meshGenerations_.size() &&
         meshGenerations_[handle.index] == handle.generation;
}

MeshHandle Renderer::CreateMesh(MeshData meshData) {
  if (!meshData.IsValid()) {
    AXION_LOG_ERROR("Renderer", "CreateMesh rejected invalid MeshData");
    return kInvalidMeshHandle;
  }
  // First empty slot wins; its generation was bumped when it was freed.
  std::size_t slot = meshSlots_.size();
  for (std::size_t i = 0; i < meshSlots_.size(); ++i) {
    if (!meshSlots_[i].has_value()) {
      slot = i;
      break;
    }
  }
  if (slot == meshSlots_.size()) {
    meshSlots_.emplace_back();
    meshGenerations_.push_back(0);
  }
  MeshEntry entry;
  entry.cpu = std::move(meshData);
  meshSlots_[slot] = std::move(entry);

#if defined(__ANDROID__)
  if (initialized_ && backend_ != nullptr && backend_->IsInitialized()) {
    if (!UploadMeshEntry(*meshSlots_[slot])) {
      AXION_LOG_ERROR("Renderer", "CreateMesh GPU upload failed");
      meshSlots_[slot].reset();
      ++meshGenerations_[slot];
      return kInvalidMeshHandle;
    }
  }
#endif
  MeshHandle handle;
  handle.index = static_cast<std::uint32_t>(slot);
  handle.generation = meshGenerations_[slot];
  AXION_LOG_INFO("Renderer", "mesh registered handle=%u gen=%u verts=%zu",
                 handle.index, handle.generation,
                 meshSlots_[slot]->cpu.vertices.size());
  return handle;
}

bool Renderer::DestroyMesh(MeshHandle handle) {
  if (!IsHandleCurrent(handle)) {
    AXION_LOG_ERROR("Renderer",
                    "DestroyMesh with stale/invalid handle %u gen=%u",
                    handle.index, handle.generation);
    return false;
  }
#if defined(__ANDROID__)
  ReleaseMeshEntry(*meshSlots_[handle.index]);
#endif
  meshSlots_[handle.index].reset();
  ++meshGenerations_[handle.index];  // invalidate outstanding copies
  return true;
}

bool Renderer::IsMeshValid(MeshHandle handle) const {
  return IsHandleCurrent(handle);
}

bool Renderer::EndFrame() {
  if (!initialized_) {
    AXION_LOG_ERROR("Renderer", "EndFrame while uninitialized");
    return false;
  }
  ++stats_.framesDrawn;
  return true;
}

#if !defined(__ANDROID__)
bool Renderer::Shutdown() {
  AXION_LOG_ERROR("Renderer", "Shutdown with no GL backend on this platform");
  return false;
}

bool Renderer::BeginFrame(const Camera& camera) {
  if (!camera.IsValid()) {
    AXION_LOG_ERROR("Renderer", "BeginFrame with invalid camera");
    return false;
  }
  if (!beginFailureLogged_) {
    AXION_LOG_ERROR("Renderer",
                    "BeginFrame with no GL backend on this platform "
                    "(OpenGL ES backend is Android-only in M1)");
    beginFailureLogged_ = true;
  }
  return false;
}

bool Renderer::Submit(MeshHandle handle, const math::Mat4& worldMatrix) {
  (void)worldMatrix;
  if (!IsHandleCurrent(handle)) {
    AXION_LOG_ERROR("Renderer", "Submit with stale/invalid handle %u",
                    handle.index);
    return false;
  }
  if (!submitFailureLogged_) {
    AXION_LOG_ERROR("Renderer", "Submit with no GL backend on this platform");
    submitFailureLogged_ = true;
  }
  return false;
}

bool Renderer::SwapBuffers() {
  AXION_LOG_ERROR("Renderer", "SwapBuffers with no GL backend on this platform");
  return false;
}
#endif  // !__ANDROID__

}  // namespace axion::renderer
