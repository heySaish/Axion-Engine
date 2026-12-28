#if defined(__ANDROID__)

#include "axion/platform/AndroidAssetFileSystem.h"

#include <array>
#include <cstdio>
#include <memory>

#include "axion/core/Log.h"

namespace axion::platform {
namespace {

struct AssetCloser {
  void operator()(AAsset* asset) const {
    if (asset != nullptr) AAsset_close(asset);
  }
};
using ScopedAsset = std::unique_ptr<AAsset, AssetCloser>;

ScopedAsset OpenAsset(AAssetManager* manager, const std::string& path) {
  return ScopedAsset(manager ? AAssetManager_open(manager, path.c_str(),
                                                  AASSET_MODE_BUFFER)
                             : nullptr);
}

bool ReadAsset(AAssetManager* manager, std::string_view relativePath,
               std::vector<std::uint8_t>& outBytes, std::string& error) {
  outBytes.clear();
  if (manager == nullptr) {
    error = "AAssetManager is null";
    return false;
  }
  if (relativePath.empty()) {
    error = "empty asset path";
    return false;
  }
  ScopedAsset asset =
      OpenAsset(manager, std::string(relativePath));
  if (!asset) {
    error = "asset not found/openable: " + std::string(relativePath);
    return false;
  }
  const off_t length = AAsset_getLength(asset.get());
  if (length < 0 ||
      static_cast<std::size_t>(length) > axion::assets::kMaxAssetBytes) {
    error = "asset '" + std::string(relativePath) + "' has invalid length " +
            std::to_string(static_cast<long long>(length));
    return false;
  }
  outBytes.resize(static_cast<std::size_t>(length));
  std::size_t offset = 0;
  while (offset < outBytes.size()) {
    const int read = AAsset_read(asset.get(), outBytes.data() + offset,
                                 outBytes.size() - offset);
    if (read < 0) {
      error = "AAsset_read failed on: " + std::string(relativePath);
      outBytes.clear();
      return false;
    }
    if (read == 0) break;  // EOF earlier than reported length: keep short read
    offset += static_cast<std::size_t>(read);
  }
  outBytes.resize(offset);
  return true;
}

}  // namespace

bool AndroidAssetFileSystem::ReadBinary(std::string_view relativePath,
                                        std::vector<std::uint8_t>& outBytes,
                                        std::string& error) const {
  return ReadAsset(assetManager_, relativePath, outBytes, error);
}

bool AndroidAssetFileSystem::ReadText(std::string_view relativePath,
                                      std::string& outText,
                                      std::string& error) const {
  std::vector<std::uint8_t> bytes;
  if (!ReadAsset(assetManager_, relativePath, bytes, error)) return false;
  outText.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  return true;
}

bool AndroidAssetFileSystem::Exists(std::string_view relativePath) const {
  if (assetManager_ == nullptr || relativePath.empty()) return false;
  ScopedAsset asset = OpenAsset(assetManager_, std::string(relativePath));
  return asset != nullptr;
}

}  // namespace axion::platform

#endif  // __ANDROID__
