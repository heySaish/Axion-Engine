#pragma once

#if defined(__ANDROID__)

#include <android/asset_manager.h>

#include "axion/assets/FileSystem.h"

namespace axion::platform {

// IFileSystem over the APK's AAssetManager (read-only, '/' relative paths
// inside assets/). Borrows the AAssetManager — GameActivity owns it for the
// activity's lifetime, which covers this object's use in the app loop.
class AndroidAssetFileSystem final : public axion::assets::IFileSystem {
 public:
  explicit AndroidAssetFileSystem(AAssetManager* assetManager)
      : assetManager_(assetManager) {}

  bool ReadBinary(std::string_view relativePath,
                  std::vector<std::uint8_t>& outBytes,
                  std::string& error) const override;
  bool ReadText(std::string_view relativePath, std::string& outText,
                std::string& error) const override;
  bool Exists(std::string_view relativePath) const override;

 private:
  AAssetManager* assetManager_ = nullptr;  // non-owning
};

}  // namespace axion::platform

#endif  // __ANDROID__
