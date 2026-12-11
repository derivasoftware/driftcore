#ifndef DRIFTCORE_DELTA_LADDERSIDE_HPP
#define DRIFTCORE_DELTA_LADDERSIDE_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/delta/Side.hpp"
#include "drift/core/delta/Neighbour.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/Perspective.hpp"

namespace drift {
namespace core {
namespace delta {

/// One version as the ladder reads it (REQ-01471-1 .. REQ-01475-1), indexed once from a sealed fact base and then
/// only read. Every walk it offers goes by key text, never by the fact base's row order, so the ladder's result does
/// not depend on the order the tool wrote the facts in: entities() sorted by key, keyed children sorted by key,
/// ordered children in the order written, neighbours sorted by (relation, direction, key).
class LadderSide {
 public:
  /// `side` says which version it is, so the tool names each key as that version does.
  LadderSide(const drift::core::facts::FactBase& facts, const IMatchHints& hints, Side side);

  const drift::core::facts::FactBase& facts() const noexcept { return facts_; }
  const std::vector<std::uint32_t>& entities() const noexcept { return byKey_; }   ///< rows, sorted by key
  std::uint32_t rowOf(std::string_view key) const;                               ///< FactBase::none() when absent
  std::string_view key(std::uint32_t row) const { return facts_.key(row); }
  std::string_view kind(std::uint32_t row) const { return facts_.kindName(facts_.kindOf(row)); }
  drift::core::facts::Perspective perspective(std::uint32_t row) const { return facts_.perspectiveOf(facts_.kindOf(row)); }
  const std::string& name(std::uint32_t row) const { return name_[row]; }
  const std::string& lineage(std::uint32_t row) const { return lineage_[row]; }
  bool ordered(std::uint32_t row) const noexcept { return ordered_[row] != 0; }
  /// A step or inside one: its key holds a position, so an equal key says nothing of what it is.
  bool positional(std::uint32_t row) const noexcept { return positional_[row] != 0; }
  std::vector<std::uint32_t> keyedChildren(std::uint32_t row) const;     ///< sorted by key
  std::vector<std::uint32_t> orderedChildren(std::uint32_t row) const;   ///< in the order written
  std::uint64_t signature(std::uint32_t row) const noexcept { return signature_[row]; }
  std::uint64_t content(std::uint32_t row) const noexcept { return content_[row]; }
  std::uint32_t weight(std::uint32_t row) const noexcept { return weight_[row]; }
  const Neighbour* neighboursBegin(std::uint32_t row) const noexcept { return nbs_.data() + nbStart_[row]; }
  const Neighbour* neighboursEnd(std::uint32_t row) const noexcept { return nbs_.data() + nbStart_[row + 1]; }

 private:
  static constexpr std::string_view kContains = "contains";   // the relation a parent and its children make
  const drift::core::facts::FactBase& facts_;
  std::vector<std::uint32_t> byKey_;       // rows sorted by key
  std::vector<std::string> name_;          // by row: the tool's name of the key
  std::vector<std::string> lineage_;       // by row: the tool's lineage, "" for none
  std::vector<std::uint8_t> ordered_;      // by row: 1 when its parent keeps its children in order
  std::vector<std::uint8_t> positional_;   // by row: 1 when it or an ancestor is ordered
  std::vector<std::uint64_t> signature_;   // by row: its content, and its name unless it is a step
  std::vector<std::uint64_t> content_;     // by row: the subtree without the element's own name
  std::vector<std::uint32_t> weight_;      // by row: semantic fields plus descendants
  std::vector<Neighbour> nbs_;             // grouped by row, sorted within
  std::vector<std::uint32_t> nbStart_;     // by row: where its neighbours start; one past the last row at the end

  std::uint32_t semanticFields(std::uint32_t row) const;                        // how many it has, for the weight
  void hashSubtree(std::uint32_t row);                                           // content_ and weight_, children first
  void indexNeighbours();
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_LADDERSIDE_HPP
