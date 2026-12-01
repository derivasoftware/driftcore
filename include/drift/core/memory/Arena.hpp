#ifndef DRIFT_CORE_MEMORY_ARENA_HPP
#define DRIFT_CORE_MEMORY_ARENA_HPP

#include <cstddef>
#include <memory_resource>
#include <vector>

#include "drift/core/memory/ArenaChunk.hpp"
#include "drift/core/memory/ArenaMark.hpp"

namespace drift {
namespace core {
namespace memory {

/// The std::pmr::memory_resource for containers that hold pointers: what it hands out never moves. Its first chunk is
/// an estimate, each further regular chunk twice the last, and a request larger than that takes a chunk sized to it;
/// a new chunk is always added after the others, so a chunk's index (and a mark) never changes. Freeing one allocation
/// gives nothing back: a rewind to a mark, a reset or a trim does. Neither copied nor moved (containers hold its
/// address); 64-byte aligned, so arenas of different workers share no cache line. Not for: plain tables (Region and
/// Column); sharing between threads.
class alignas(64) Arena final : public std::pmr::memory_resource {
 public:
  static constexpr std::size_t kMinimumChunk = 256;
  static constexpr std::size_t kMaxAlignment = 4096;

  explicit Arena(std::size_t estimate = kMinimumChunk);
  Arena(Arena&&) = delete;  // and so no copy and no assignment either: containers hold its address
  ~Arena() override;

  ArenaMark mark() const noexcept { return ArenaMark{current_, used_}; }
  void rewind(ArenaMark mark) noexcept;  ///< never forward: a mark ahead, or of a chunk gone, is a misuse
  void reset() noexcept { rewind(ArenaMark{}); }
  void trim() noexcept;  ///< every chunk past the first given back; only with nothing in use

  std::size_t chunks() const noexcept { return chunks_.size(); }
  std::size_t inUse() const noexcept { return before_ + used_; }  ///< without the unused tails of earlier chunks
  std::size_t highWater() const noexcept { return highWater_; }
  std::size_t allocations() const noexcept { return allocations_; }

 private:
  static constexpr std::size_t kNoFit = static_cast<std::size_t>(-1);
  static std::size_t roundUp(std::size_t value, std::size_t step) noexcept { return (value + step - 1) / step * step; }
  /// the bytes from `used` that a request needs in a chunk at `base` of `size`: its padding plus its size; kNoFit when
  /// it does not fit
  static std::size_t fit(const std::byte* base, std::size_t size, std::size_t used, std::size_t bytes,
                         std::size_t alignment) noexcept;
  void* do_allocate(std::size_t bytes, std::size_t alignment) override;
  void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) noexcept override;
  bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

  std::vector<ArenaChunk> chunks_;
  std::size_t current_ = 0;
  std::size_t used_ = 0;
  std::size_t before_ = 0;    ///< the filled bytes of the chunks before the current one
  std::size_t nextSize_ = 0;  ///< the next regular chunk's size
  std::size_t highWater_ = 0;
  std::size_t allocations_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_ARENA_HPP
