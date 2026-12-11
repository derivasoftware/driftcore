#include "drift/core/delta/LadderSide.hpp"

#include <algorithm>
#include <utility>

#include "drift/core/delta/FieldClasses.hpp"
#include "drift/core/delta/FieldHash.hpp"
#include "drift/core/facts/Containment.hpp"
#include "drift/core/facts/FieldClass.hpp"

namespace drift {
namespace core {
namespace delta {

LadderSide::LadderSide(const facts::FactBase& facts, const IMatchHints& hints, Side side) : facts_(facts) {
  const std::uint32_t n = facts_.entities();
  byKey_.resize(n);
  for (std::uint32_t row = 0; row < n; ++row) byKey_[row] = row;
  std::sort(byKey_.begin(), byKey_.end(),
            [this](std::uint32_t x, std::uint32_t y) { return facts_.key(x) < facts_.key(y); });
  name_.resize(n);
  lineage_.resize(n);
  ordered_.assign(n, 0);
  positional_.assign(n, 0);
  signature_.assign(n, 0);
  content_.assign(n, 0);
  weight_.assign(n, 0);
  for (std::uint32_t row = 0; row < n; ++row) {
    name_[row] = hints.name(side, key(row), kind(row));  // as this version names it (DS-1089)
    lineage_[row] = hints.lineage(side, key(row), kind(row));
    const std::uint32_t parent = facts_.parentOf(row);
    if (parent != facts::FactBase::none()) {
      ordered_[row] = facts_.childrenOf(facts_.kindOf(parent)) == facts::Containment::Ordered ? 1 : 0;
    }
  }
  for (std::uint32_t row = 0; row < n; ++row) {
    for (std::uint32_t at = row; at != facts::FactBase::none() && positional_[row] == 0; at = facts_.parentOf(at)) {
      positional_[row] = ordered_[at];
    }
  }
  for (std::uint32_t row : byKey_) {
    if (facts_.parentOf(row) == facts::FactBase::none()) hashSubtree(row);
  }
  // What a step is: its content, children included (a frame is what it holds). Its key is a position, so its name
  // says nothing; a keyed entity's name is part of what it is.
  for (std::uint32_t row = 0; row < n; ++row) {
    signature_[row] = ordered_[row] != 0 ? content_[row] : FieldHash::mix(content_[row], FieldHash::text(name_[row]));
  }
  indexNeighbours();
}

std::uint32_t LadderSide::rowOf(std::string_view key) const { return facts_.entityOf(key); }

std::vector<std::uint32_t> LadderSide::keyedChildren(std::uint32_t row) const {
  std::vector<std::uint32_t> out;
  for (std::uint32_t child : facts_.children(row)) {
    if (!ordered(child)) out.push_back(child);
  }
  std::sort(out.begin(), out.end(), [this](std::uint32_t x, std::uint32_t y) { return key(x) < key(y); });
  return out;
}

std::vector<std::uint32_t> LadderSide::orderedChildren(std::uint32_t row) const {
  std::vector<std::uint32_t> out;
  for (std::uint32_t child : facts_.children(row)) {
    if (ordered(child)) out.push_back(child);
  }
  return out;
}

std::uint32_t LadderSide::semanticFields(std::uint32_t row) const {
  std::uint32_t count = 0;
  for (const auto& value : facts_.values(row)) {
    if (facts_.classOf(value.first) == facts::FieldClass::Semantic) ++count;
  }
  return count;
}

void LadderSide::hashSubtree(std::uint32_t row) {
  // Children first; a tree's depth is the model's nesting, a handful of levels.
  for (std::uint32_t child : facts_.children(row)) hashSubtree(child);
  // Kind and semantic fields, perspective, then the children: keyed by name, ordered in order; never its own key.
  std::uint64_t h = FieldHash::mix(FieldHash::of(facts_, row, FieldClasses::semantic()),
                                   static_cast<std::uint64_t>(perspective(row)));
  std::uint32_t w = semanticFields(row);
  std::vector<std::pair<std::string_view, std::uint64_t>> keyed;
  std::vector<std::uint64_t> inOrder;
  for (std::uint32_t child : facts_.children(row)) {
    w += 1 + weight_[child];
    if (ordered(child)) {
      inOrder.push_back(content_[child]);
    } else {
      keyed.emplace_back(name_[child], content_[child]);
    }
  }
  std::sort(keyed.begin(), keyed.end());
  h = FieldHash::mix(h, keyed.size());
  for (const auto& [name, child] : keyed) h = FieldHash::mix(FieldHash::mix(h, FieldHash::text(name)), child);
  h = FieldHash::mix(h, inOrder.size());
  for (std::uint64_t child : inOrder) h = FieldHash::mix(h, child);
  content_[row] = h;
  weight_[row] = w;
}

void LadderSide::indexNeighbours() {
  const std::uint32_t n = facts_.entities();
  std::vector<std::pair<std::uint32_t, Neighbour>> all;
  for (std::uint32_t r = 0; r < facts_.relations(); ++r) {
    const std::string_view rel = facts_.relationKindName(facts_.relationKindOf(r));
    const std::uint32_t from = facts_.entityOf(facts_.from(r));
    const std::uint32_t to = facts_.entityOf(facts_.to(r));
    if (from != facts::FactBase::none() && to != facts::FactBase::none()) {
      all.push_back({from, Neighbour{rel, '>', to}});
      all.push_back({to, Neighbour{rel, '<', from}});
    }
  }
  for (std::uint32_t row = 0; row < n; ++row) {
    const std::uint32_t parent = facts_.parentOf(row);
    if (parent != facts::FactBase::none()) {
      all.push_back({row, Neighbour{kContains, '<', parent}});
      all.push_back({parent, Neighbour{kContains, '>', row}});
    }
  }
  // Within a row by (relation, direction, the other's key): the order a tool wrote the relations in is not seen.
  std::sort(all.begin(), all.end(), [this](const auto& x, const auto& y) {
    if (x.first != y.first) return x.first < y.first;
    if (x.second.relation != y.second.relation) return x.second.relation < y.second.relation;
    if (x.second.direction != y.second.direction) return x.second.direction < y.second.direction;
    return key(x.second.other) < key(y.second.other);
  });
  all.erase(std::unique(all.begin(), all.end(),
                        [](const auto& x, const auto& y) { return x.first == y.first && x.second == y.second; }),
            all.end());
  nbStart_.assign(n + 1, 0);
  nbs_.reserve(all.size());
  for (const auto& [row, nb] : all) {
    ++nbStart_[row + 1];
    nbs_.push_back(nb);
  }
  for (std::uint32_t row = 0; row < n; ++row) nbStart_[row + 1] += nbStart_[row];
}

}  // namespace delta
}  // namespace core
}  // namespace drift
