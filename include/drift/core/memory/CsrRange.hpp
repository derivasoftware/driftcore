#ifndef DRIFT_CORE_MEMORY_CSRRANGE_HPP
#define DRIFT_CORE_MEMORY_CSRRANGE_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace memory {

/// A node's targets in a Csr: a view, valid until the next build or reset; never stored in a row.
struct CsrRange {
  const std::uint32_t* first = nullptr;
  const std::uint32_t* last = nullptr;
  const std::uint32_t* begin() const noexcept { return first; }
  const std::uint32_t* end() const noexcept { return last; }
  std::uint32_t size() const noexcept { return static_cast<std::uint32_t>(last - first); }
  bool empty() const noexcept { return first == last; }
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_CSRRANGE_HPP
