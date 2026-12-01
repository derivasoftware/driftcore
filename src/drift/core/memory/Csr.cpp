#include "drift/core/memory/Csr.hpp"

#include <stdexcept>
#include <string>

#include "drift/core/memory/LimitExceeded.hpp"

namespace drift {
namespace core {
namespace memory {

Csr::Csr(std::size_t estimateNodes, std::size_t estimateEdges)
    : offsets_(estimateNodes + 1), targets_(estimateEdges), cursor_(estimateNodes) {}

void Csr::build(std::uint32_t nodes, const Column<std::uint32_t>& from, const Column<std::uint32_t>& to) {
  // everything checked and every column's room made before anything is written (the strong guarantee)
  if (from.size() != to.size())
    throw std::invalid_argument("Csr::build: " + std::to_string(from.size()) + " from and " + std::to_string(to.size()) +
                                " to");
  const std::size_t limit = BlockSource::reach(Reach::CsrNodes);
  if (nodes > limit) throw LimitExceeded("Csr", limit, nodes);
  const std::uint32_t edges = from.size();
  const std::uint32_t* f = from.data();
  for (std::uint32_t i = 0; i < edges; ++i)
    if (f[i] >= nodes)
      throw std::invalid_argument("Csr::build: pair " + std::to_string(i) + " is from node " + std::to_string(f[i]) +
                              " of " + std::to_string(nodes));
  offsets_.reserve(static_cast<std::size_t>(nodes) + 1);
  targets_.reserve(edges);
  cursor_.reserve(nodes);
  // written: counts, then starts, then each pair at its node's cursor (the given order kept)
  offsets_.reset();
  targets_.reset();
  cursor_.reset();
  offsets_.append(static_cast<std::size_t>(nodes) + 1, 0u);
  std::uint32_t* o = offsets_.data();
  for (std::uint32_t i = 0; i < edges; ++i) ++o[f[i] + 1];
  for (std::uint32_t n = 0; n < nodes; ++n) o[n + 1] += o[n];
  cursor_.append(o, nodes);
  targets_.append(edges, 0u);
  std::uint32_t* t = targets_.data();
  std::uint32_t* c = cursor_.data();
  const std::uint32_t* d = to.data();
  for (std::uint32_t i = 0; i < edges; ++i) t[c[f[i]]++] = d[i];
}

void Csr::reset() noexcept {
  offsets_.reset();
  targets_.reset();
  cursor_.reset();
}

}  // namespace memory
}  // namespace core
}  // namespace drift
