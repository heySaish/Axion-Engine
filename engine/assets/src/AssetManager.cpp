#include "axion/assets/AssetManager.h"

#include "axion/core/Log.h"

namespace axion::assets {

const std::string* AssetManager::LoadTextCached(std::string_view path,
                                                std::string& error) {
  const std::string key(path);
  const auto it = textCache_.find(key);
  if (it != textCache_.end()) {
    ++stats_.hits;
    return &it->second;
  }
  ++stats_.misses;
  std::string text;
  if (!fileSystem_.ReadText(path, text, error)) {
    AXION_LOG_ERROR("Assets", "text load failed for '%.*s': %s",
                    static_cast<int>(path.size()), path.data(), error.c_str());
    return nullptr;
  }
  auto [inserted, ok] = textCache_.emplace(key, std::move(text));
  (void)ok;
  return &inserted->second;
}

const std::vector<std::uint8_t>* AssetManager::LoadBinaryCached(
    std::string_view path, std::string& error) {
  const std::string key(path);
  const auto it = binaryCache_.find(key);
  if (it != binaryCache_.end()) {
    ++stats_.hits;
    return &it->second;
  }
  ++stats_.misses;
  std::vector<std::uint8_t> bytes;
  if (!fileSystem_.ReadBinary(path, bytes, error)) {
    AXION_LOG_ERROR("Assets", "binary load failed for '%.*s': %s",
                    static_cast<int>(path.size()), path.data(), error.c_str());
    return nullptr;
  }
  auto [inserted, ok] = binaryCache_.emplace(key, std::move(bytes));
  (void)ok;
  return &inserted->second;
}

void AssetManager::ClearCache() {
  textCache_.clear();
  binaryCache_.clear();
}

}  // namespace axion::assets
