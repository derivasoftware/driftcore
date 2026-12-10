#ifndef DRIFTCORE_DELTA_HASH64_HPP
#define DRIFTCORE_DELTA_HASH64_HPP

#include <cstdint>
#include <string_view>

namespace drift {
namespace core {
namespace delta {

/// The delta's one hash (REQ-01472-1): FNV-1a over bytes, folded with a 64-bit finaliser. Text is hashed with its
/// length, so ("ab","c") and ("a","bc") differ. Stable across runs, builds and platforms: a hash may be compared
/// between two versions read by two processes.
class Hash64 {
 public:
  static constexpr std::uint64_t kSeed = 0xcbf29ce484222325ull;
  static std::uint64_t text(std::uint64_t h, std::string_view bytes) noexcept;
  static std::uint64_t number(std::uint64_t h, std::uint64_t value) noexcept;
  static std::uint64_t finish(std::uint64_t h) noexcept;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_HASH64_HPP
