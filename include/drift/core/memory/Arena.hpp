#ifndef DRIFT_CORE_MEMORY_ARENA_HPP
#define DRIFT_CORE_MEMORY_ARENA_HPP

#include <cstddef>
#include <memory>
#include <memory_resource>
#include <vector>

namespace drift {
namespace core {
namespace memory {

/// Where an Arena was: the chunk being filled and the bytes used in it.
struct ArenaMark {
  std::size_t chunk = 0;
  std::size_t used = 0;
};

/// One block of an Arena.
struct ArenaChunk {
  std::unique_ptr<std::byte[]> bytes;
  std::size_t size = 0;
};

/// A std::pmr::memory_resource for the containers that hold pointers: what it hands out never moves, so it grows by
/// chunks. Its first chunk is an estimate (a run's small-buffer: large enough that most runs never take a second);
/// each later chunk is at least as large. Freeing one allocation does nothing; mark() and rewind() give back
/// everything allocated since a mark (backtracking), reset() everything, keeping every chunk for the next run, and
/// trim() gives back the chunks past the first. Not thread-safe: one per run or per thread.
class Arena : public std::pmr::memory_resource {
 public:
  explicit Arena(std::size_t estimate);

  ArenaMark mark() const { return ArenaMark{current_, used_}; }
  void rewind(ArenaMark mark);  ///< give back every allocation made after the mark
  void reset() { rewind(ArenaMark{}); }
  void trim();             ///< keep only the first chunk (after a reset)

  std::size_t chunks() const { return chunks_.size(); }
  std::size_t inUse() const;                             ///< bytes handed out and not given back
  std::size_t highWater() const { return highWater_; }   ///< the most in use at once: the next run's estimate
  std::size_t allocations() const { return allocations_; }

 private:
  void* do_allocate(std::size_t bytes, std::size_t alignment) override;
  void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override;  // nothing: rewind or reset gives back
  bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

  std::vector<ArenaChunk> chunks_;
  std::size_t current_ = 0;  ///< the chunk being filled
  std::size_t used_ = 0;     ///< bytes used in it
  std::size_t highWater_ = 0;
  std::size_t allocations_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_ARENA_HPP
