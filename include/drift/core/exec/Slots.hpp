#ifndef DRIFT_CORE_EXEC_SLOTS_HPP
#define DRIFT_CORE_EXEC_SLOTS_HPP

#include <cstddef>
#include <type_traits>
#include <vector>

namespace drift {
namespace core {
namespace exec {

/// One fixed slot per index of a phase: unit i writes only slot i, so units never share a place to write and the
/// results are read back in index order, never in completion order. The slots are made before the phase and never
/// move during it. Not for bool (std::vector<bool> packs its slots into shared words).
template <typename T>
class Slots {
  static_assert(!std::is_same<T, bool>::value, "Slots<bool> would share words between slots");

 public:
  explicit Slots(std::size_t n) : slots_(n) {}

  T& at(std::size_t i) { return slots_.at(i); }
  const T& at(std::size_t i) const { return slots_.at(i); }
  std::size_t size() const { return slots_.size(); }
  const std::vector<T>& all() const { return slots_; }

 private:
  std::vector<T> slots_;
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_SLOTS_HPP
