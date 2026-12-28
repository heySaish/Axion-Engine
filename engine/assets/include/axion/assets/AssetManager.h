#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "axion/assets/FileSystem.h"

namespace axion::assets {

// Caching byte/text loader over a borrowed IFileSystem. This is a foundation,
// not a decoded-resource system: no textures/models/decoders live here yet
// (see ROADMAP M2/M3). Cached entries are owned in unordered_map nodes, so
// returned pointers stay valid across later insertions/rehashes but dangle
// once the manager is destroyed — copy out anything that must outlive it.
class AssetManager {
 public:
  struct CacheStats {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
  };

  // `fileSystem` is non-owning and must outlive this manager.
  explicit AssetManager(const IFileSystem& fileSystem) : fileSystem_(fileSystem) {}

  AssetManager(const AssetManager&) = delete;
  AssetManager& operator=(const AssetManager&) = delete;

  // Returns nullptr (and logs) on failure; `error` receives the reason.
  const std::string* LoadTextCached(std::string_view path, std::string& error);
  const std::vector<std::uint8_t>* LoadBinaryCached(std::string_view path,
                                                     std::string& error);

  void ClearCache();
  CacheStats Stats() const { return stats_; }
  std::size_t CachedTextCount() const { return textCache_.size(); }
  std::size_t CachedBinaryCount() const { return binaryCache_.size(); }

 private:
  const IFileSystem& fileSystem_;
  std::unordered_map<std::string, std::string> textCache_;
  std::unordered_map<std::string, std::vector<std::uint8_t>> binaryCache_;
  CacheStats stats_{};
};

}  // namespace axion::assets
