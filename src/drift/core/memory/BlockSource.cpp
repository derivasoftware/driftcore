#include "drift/core/memory/BlockSource.hpp"

#include <cstring>
#include <new>

#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

namespace {
constexpr std::size_t kKinds = 6;
constexpr std::size_t kDefaultReach[kKinds] = {
    0xFFFFFFFFu,       // RegionBytes
    0xFFFFFFFFu,       // ColumnRows
    std::size_t{1} << 30,  // StringsNames
    0xFFFFFFFFu,       // StringsBytes
    0xFFFFFFFEu,       // CsrNodes
    0xFFFFFFFFu,       // BitsetIds
};
constexpr std::string_view kName[kKinds] = {"Region", "Column", "Strings names", "Strings bytes", "Csr", "Bitset"};

#if defined(DRIFT_MEMORY_TESTING)
struct Seam {  // the tests' settings, all at their defaults when restored
  std::size_t failAt = 0;
  std::size_t taken = 0;
  std::size_t reach[kKinds] = {kDefaultReach[0], kDefaultReach[1], kDefaultReach[2],
                               kDefaultReach[3], kDefaultReach[4], kDefaultReach[5]};
  bool hashForced = false;
  std::uint32_t hash = 0;
};
Seam& seam() noexcept {
  static Seam s;
  return s;
}
#endif

}  // namespace

std::byte* BlockSource::take(std::size_t bytes) {
#if defined(DRIFT_MEMORY_TESTING)
  Seam& s = seam();
  ++s.taken;
  if (s.failAt != 0 && --s.failAt == 0) throw std::bad_alloc();
#endif
  void* block = ::operator new(bytes, std::align_val_t{kAlignment});
  std::memset(block, 0, bytes);
  return static_cast<std::byte*>(block);
}

void BlockSource::give(std::byte* block, std::size_t bytes) noexcept {
  static_cast<void>(bytes);  // the unsized form: sized deallocation is not on by default in every compiler
  if (block != nullptr) ::operator delete(block, std::align_val_t{kAlignment});
}

std::size_t BlockSource::reach(Reach kind) noexcept {
#if defined(DRIFT_MEMORY_TESTING)
  return seam().reach[static_cast<std::size_t>(kind)];
#else
  return kDefaultReach[static_cast<std::size_t>(kind)];
#endif
}

std::uint32_t BlockSource::hashed(std::uint32_t computed) noexcept {
#if defined(DRIFT_MEMORY_TESTING)
  if (seam().hashForced) return seam().hash;
#endif
  return computed;
}

#if defined(DRIFT_MEMORY_TESTING)
void BlockSource::failAt(std::size_t nth) noexcept { seam().failAt = nth; }

void BlockSource::lowerReach(std::string_view type, std::size_t limit) noexcept {
  std::size_t k = 0;
  while (k + 1 < kKinds && kName[k] != type) ++k;
  Misuse::expect(kName[k] == type, "BlockSource::lowerReach", "a type with no limit");
  seam().reach[k] = limit;
}

void BlockSource::forceHash(std::uint32_t hash) noexcept {
  seam().hashForced = true;
  seam().hash = hash;
}

std::size_t BlockSource::taken() noexcept { return seam().taken; }

void BlockSource::restore() noexcept {
  const std::size_t taken = seam().taken;  // the count runs on; a test reads differences
  seam() = Seam{};
  seam().taken = taken;
}
#else
// outside a testing build the seam does nothing: no failure, no limit lowered, no hash forced, no count
void BlockSource::failAt(std::size_t) noexcept {}
void BlockSource::lowerReach(std::string_view, std::size_t) noexcept {}
void BlockSource::forceHash(std::uint32_t) noexcept {}
std::size_t BlockSource::taken() noexcept { return 0; }
void BlockSource::restore() noexcept {}
#endif

}  // namespace memory
}  // namespace core
}  // namespace drift
