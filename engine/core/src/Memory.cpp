#include "axion/core/Memory.h"

#include <cstdint>
#include <cstdlib>

#include "axion/core/Log.h"

namespace axion::core {
namespace {

bool IsPowerOfTwo(std::size_t value) {
  return value != 0 && (value & (value - 1)) == 0;
}

}  // namespace

Arena::Arena(std::size_t capacityBytes) : capacity_(capacityBytes) {
  if (capacityBytes == 0) {
    AXION_LOG_ERROR("Memory", "Arena created with zero capacity");
    return;
  }
  buffer_ = static_cast<char*>(std::malloc(capacityBytes));
  if (buffer_ == nullptr) {
    AXION_LOG_ERROR("Memory", "Arena malloc(%zu) failed", capacityBytes);
  }
}

Arena::~Arena() { std::free(buffer_); }

void* Arena::Allocate(std::size_t size, std::size_t alignment) {
  if (buffer_ == nullptr) {
    AXION_LOG_ERROR("Memory", "Allocate on empty arena (size=%zu)", size);
    return nullptr;
  }
  if (size == 0) return nullptr;
  if (!IsPowerOfTwo(alignment)) {
    AXION_LOG_ERROR("Memory", "alignment %zu is not a power of two", alignment);
    return nullptr;
  }
  const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(buffer_);
  const std::size_t padding =
      (alignment - (static_cast<std::size_t>(base + offset_) & (alignment - 1))) &
      (alignment - 1);
  const std::size_t start = offset_ + padding;
  if (start > capacity_ || size > capacity_ - start) {
    AXION_LOG_ERROR("Memory",
                    "arena overflow: requested %zu bytes at offset %zu/%zu",
                    size, start, capacity_);
    return nullptr;
  }
  offset_ = start + size;
  ++allocationCount_;
  return buffer_ + start;
}

void Arena::Reset() {
  offset_ = 0;
  allocationCount_ = 0;
}

}  // namespace axion::core
