#pragma once

#include <cstddef>
#include <cstdint>

namespace axion::core {

// Single-buffer linear (bump) arena for frame/transient allocations.
// Owns its storage; Allocate() never moves existing blocks. Reset() rewinds
// the offset for reuse and invalidates every previously returned pointer by
// contract. Allocation failure (overflow / bad alignment / zero size) logs an
// error and returns nullptr — callers must check. Not thread-safe by design:
// one arena per thread/phase.
class Arena {
 public:
  explicit Arena(std::size_t capacityBytes);
  ~Arena();

  Arena(const Arena&) = delete;
  Arena& operator=(const Arena&) = delete;
  Arena(Arena&&) = delete;
  Arena& operator=(Arena&&) = delete;

  void* Allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t));

  template <typename T>
  T* AllocateArray(std::size_t count) {
    if (count == 0) return nullptr;
    if (count > static_cast<std::size_t>(-1) / sizeof(T)) return nullptr;
    return static_cast<T*>(Allocate(count * sizeof(T), alignof(T)));
  }

  void Reset();
  std::size_t Capacity() const { return capacity_; }
  std::size_t UsedBytes() const { return offset_; }
  std::uint64_t AllocationCount() const { return allocationCount_; }
  bool Empty() const { return buffer_ == nullptr; }

 private:
  char* buffer_ = nullptr;
  std::size_t capacity_ = 0;
  std::size_t offset_ = 0;
  std::uint64_t allocationCount_ = 0;
};

}  // namespace axion::core
