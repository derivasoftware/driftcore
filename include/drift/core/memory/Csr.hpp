#ifndef DRIFT_CORE_MEMORY_CSR_HPP
#define DRIFT_CORE_MEMORY_CSR_HPP

#include <cstdint>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Misuse.hpp"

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

/// A relation's adjacency as plain data (compressed sparse rows): node n's targets are targets[offsets[n] ..
/// offsets[n+1]), in the order the pairs were given. Built from a flat (from, to) table; the inverse is the same build
/// with the columns swapped. A build is checked whole before anything is written, and reuses the columns.
/// Not for: a relation that changes without a rebuild.
class Csr {
 public:
  explicit Csr(std::size_t estimateNodes = 0, std::size_t estimateEdges = 0);

  /// over nodes [0, nodes) from pairs (from[i], to[i]); std::invalid_argument for columns of two lengths,
  /// a from past the nodes too (the Owner: bad input throws), LimitExceeded past the node limit; each leaves the last build
  void build(std::uint32_t nodes, const Column<std::uint32_t>& from, const Column<std::uint32_t>& to);
  CsrRange targets(std::uint32_t node) const noexcept {
    DRIFT_MEMORY_EXPECT(node < nodes(), "Csr::targets", "a node past the nodes");
    const std::uint32_t* t = targets_.data();
    const std::uint32_t* o = offsets_.data();
    return CsrRange{t + o[node], t + o[node + 1]};
  }
  std::uint32_t nodes() const noexcept { return offsets_.empty() ? 0 : offsets_.size() - 1; }
  std::uint32_t edges() const noexcept { return targets_.size(); }
  std::size_t relocations() const noexcept {
    return offsets_.relocations() + targets_.relocations() + cursor_.relocations();
  }
  void reset() noexcept;

 private:
  Column<std::uint32_t> offsets_;
  Column<std::uint32_t> targets_;
  Column<std::uint32_t> cursor_;  ///< the build's scratch, kept for the next one
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_CSR_HPP
