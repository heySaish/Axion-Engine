#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace axion::assets {

// Hard cap for a single asset read. Prevents a corrupt/hostile asset table
// from turning into an unbounded allocation. Raise deliberately, with a
// per-format review, not by editing call sites.
inline constexpr std::size_t kMaxAssetBytes = 64u * 1024u * 1024u;

// Read-only byte/text source. Implementations: StdFileSystem (host/editor,
// confined to a root directory) and the Android AAssetManager one in
// axion::platform. Paths are '/'-separated, relative to the source root or
// the APK assets root. All reads are synchronous; there is no async/streaming
// asset pipeline in M1. Failures return false and set `error` (never silent).
class IFileSystem {
 public:
  virtual ~IFileSystem() = default;

  virtual bool ReadBinary(std::string_view relativePath,
                          std::vector<std::uint8_t>& outBytes,
                          std::string& error) const = 0;
  virtual bool ReadText(std::string_view relativePath, std::string& outText,
                        std::string& error) const = 0;
  virtual bool Exists(std::string_view relativePath) const = 0;
};

// Host file system confined to `rootDirectory`: absolute paths and any path
// escaping the root via ".." are rejected.
class StdFileSystem final : public IFileSystem {
 public:
  explicit StdFileSystem(std::filesystem::path rootDirectory);

  bool ReadBinary(std::string_view relativePath,
                  std::vector<std::uint8_t>& outBytes,
                  std::string& error) const override;
  bool ReadText(std::string_view relativePath, std::string& outText,
                std::string& error) const override;
  bool Exists(std::string_view relativePath) const override;

  const std::filesystem::path& Root() const { return root_; }

 private:
  bool Resolve(std::string_view relativePath, std::filesystem::path& outPath,
               std::string& error) const;

  std::filesystem::path root_;
};

}  // namespace axion::assets
