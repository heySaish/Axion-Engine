#include "axion/assets/FileSystem.h"

#include <fstream>

namespace axion::assets {
namespace {

bool PathIsWithin(const std::filesystem::path& root,
                  const std::filesystem::path& candidate) {
  // Component-wise prefix check on lexically normalized paths.
  auto rootIt = root.begin();
  auto candIt = candidate.begin();
  for (; rootIt != root.end(); ++rootIt, ++candIt) {
    if (candIt == candidate.end() || *candIt != *rootIt) return false;
  }
  return true;
}

}  // namespace

StdFileSystem::StdFileSystem(std::filesystem::path rootDirectory)
    : root_(std::move(rootDirectory)) {}

bool StdFileSystem::Resolve(std::string_view relativePath,
                            std::filesystem::path& outPath,
                            std::string& error) const {
  if (relativePath.empty()) {
    error = "empty asset path";
    return false;
  }
  const std::filesystem::path relative(relativePath);
  if (relative.is_absolute() || relative.has_root_directory()) {
    error = "absolute asset path rejected: " + std::string(relativePath);
    return false;
  }
  const std::filesystem::path rootNormal = root_.lexically_normal();
  const std::filesystem::path joined = (rootNormal / relative).lexically_normal();
  if (!PathIsWithin(rootNormal, joined)) {
    error = "asset path escapes root: " + std::string(relativePath);
    return false;
  }
  outPath = joined;
  return true;
}

bool StdFileSystem::ReadBinary(std::string_view relativePath,
                               std::vector<std::uint8_t>& outBytes,
                               std::string& error) const {
  outBytes.clear();
  std::filesystem::path path;
  if (!Resolve(relativePath, path, error)) return false;

  std::error_code ec;
  const auto fileSize = std::filesystem::file_size(path, ec);
  if (ec) {
    error = "cannot stat asset '" + std::string(relativePath) +
            "': " + ec.message();
    return false;
  }
  if (fileSize > kMaxAssetBytes) {
    error = "asset '" + std::string(relativePath) + "' is " +
            std::to_string(fileSize) + " bytes, over the " +
            std::to_string(kMaxAssetBytes) + "-byte limit";
    return false;
  }

  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    error = "cannot open asset: " + std::string(relativePath);
    return false;
  }
  outBytes.resize(static_cast<std::size_t>(fileSize));
  if (fileSize > 0) {
    stream.read(reinterpret_cast<char*>(outBytes.data()),
                static_cast<std::streamsize>(fileSize));
    if (!stream) {
      error = "short read on asset: " + std::string(relativePath);
      outBytes.clear();
      return false;
    }
  }
  return true;
}

bool StdFileSystem::ReadText(std::string_view relativePath, std::string& outText,
                             std::string& error) const {
  std::vector<std::uint8_t> bytes;
  if (!ReadBinary(relativePath, bytes, error)) return false;
  outText.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  return true;
}

bool StdFileSystem::Exists(std::string_view relativePath) const {
  std::filesystem::path path;
  std::string error;
  if (!Resolve(relativePath, path, error)) return false;
  std::error_code ec;
  return std::filesystem::is_regular_file(path, ec);
}

}  // namespace axion::assets
