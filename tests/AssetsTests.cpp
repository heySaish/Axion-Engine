#include <filesystem>
#include <fstream>
#include <string>

#include "TestHarness.h"
#include "axion/assets/AssetManager.h"
#include "axion/assets/FileSystem.h"

using namespace axion::assets;
namespace fs = std::filesystem;

namespace {

struct TempTree {
  fs::path root;
  explicit TempTree(const char* name) {
    root = fs::temp_directory_path() / (std::string("axion-tests-") + name);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "data");
  }
  ~TempTree() {
    std::error_code ec;
    fs::remove_all(root, ec);
  }
  void Write(const fs::path& relative, const std::string& contents) const {
    std::ofstream stream(root / relative, std::ios::binary);
    stream << contents;
  }
};

}  // namespace

TEST_CASE(StdFileSystemReadsTextAndBinary) {
  TempTree tree("read");
  tree.Write("data/hello.txt", "hello axion");
  StdFileSystem fileSystem(tree.root);
  EXPECT_TRUE(fileSystem.Exists("data/hello.txt"));
  EXPECT_FALSE(fileSystem.Exists("data/missing.txt"));
  std::string text;
  std::string error;
  EXPECT_TRUE(fileSystem.ReadText("data/hello.txt", text, error));
  EXPECT_EQ(text, std::string("hello axion"));
  std::vector<std::uint8_t> bytes;
  EXPECT_TRUE(fileSystem.ReadBinary("data/hello.txt", bytes, error));
  EXPECT_EQ(bytes.size(), 11u);
}

TEST_CASE(StdFileSystemRejectsMissingAndEscapingPaths) {
  TempTree tree("escape");
  tree.Write("data/ok.txt", "ok");
  StdFileSystem fileSystem(tree.root);
  std::string text;
  std::string error;
  EXPECT_FALSE(fileSystem.ReadText("data/missing.txt", text, error));
  EXPECT_FALSE(error.empty());
  EXPECT_FALSE(fileSystem.ReadText("../outside.txt", text, error));
  EXPECT_FALSE(fileSystem.ReadText("data/../../outside.txt", text, error));
  EXPECT_FALSE(fileSystem.ReadText("/etc/passwd", text, error));
  EXPECT_FALSE(fileSystem.Exists("../outside.txt"));
}

TEST_CASE(AssetManagerCachesAndReportsStats) {
  TempTree tree("cache");
  tree.Write("data/hello.txt", "cached!");
  StdFileSystem fileSystem(tree.root);
  AssetManager assets(fileSystem);
  std::string error;
  const std::string* first = assets.LoadTextCached("data/hello.txt", error);
  EXPECT_TRUE(first != nullptr);
  if (first) EXPECT_EQ(*first, std::string("cached!"));
  // Rewrite on disk: cache must still serve the first copy.
  tree.Write("data/hello.txt", "changed!");
  const std::string* second = assets.LoadTextCached("data/hello.txt", error);
  EXPECT_EQ(first, second);
  if (second) EXPECT_EQ(*second, std::string("cached!"));
  EXPECT_EQ(assets.Stats().hits, 1u);
  EXPECT_EQ(assets.Stats().misses, 1u);
  EXPECT_EQ(assets.CachedTextCount(), 1u);
  EXPECT_TRUE(assets.LoadTextCached("data/nope.txt", error) == nullptr);
  EXPECT_FALSE(error.empty());
  assets.ClearCache();
  EXPECT_EQ(assets.CachedTextCount(), 0u);
  const std::string* reloaded = assets.LoadTextCached("data/hello.txt", error);
  if (reloaded) EXPECT_EQ(*reloaded, std::string("changed!"));
}
