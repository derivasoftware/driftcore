#include "drift/core/delta/LadderRun.hpp"

#include <algorithm>
#include <iterator>
#include <map>
#include <string>
#include <tuple>
#include <utility>

#include "drift/core/delta/NeighbourVote.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/Vote.hpp"
#include "drift/core/exec/Slots.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace drift {
namespace core {
namespace delta {

LadderRun::LadderRun(const LadderSide& before, const LadderSide& after, const IMatchHints& hints,
                     const exec::IExecutor& executor)
    : before_(before), after_(after), hints_(hints), executor_(executor) {
  const std::uint32_t n = before_.facts().entities();
  pairBefore_.assign(n, kNone);
  pairAfter_.assign(after_.facts().entities(), kNone);
  level_.assign(n, 0);
  rule_.assign(n, Rule::Key);
  evidence_.assign(n, std::string());
  proposed_.assign(n, 0);
  mergedBefore_.assign(n, 0);
  mergedAfter_.assign(after_.facts().entities(), 0);
}

Correspondence LadderRun::run() {
  // 1 identity: equal keys.
  for (std::uint32_t x : before_.entities()) {
    const std::uint32_t y = after_.rowOf(before_.key(x));
    if (y != kNone) take(x, y, 1, Rule::Key, "same key");
  }
  // Steps are positions, not identities, and so are the keys of what they hold: let them go, and realign them
  // under their paired parents, their own children carried and aligned with them.
  for (std::uint32_t x : before_.entities()) {
    if (before_.positional(x) && pairBefore_[x] != kNone) drop(x);
  }
  // 2 anchors and propagation.
  for (std::uint32_t x : before_.entities()) {
    if (pairBefore_[x] != kNone) align(x, pairBefore_[x]);
  }
  fixpoint(2);
  // 3 lineage, then propagation again.
  lineageRound();
  fixpoint(3);
  // 3 again: members moved up to an owner their old owner derives from, as the tool says; what they anchor propagates
  if (liftRound() > 0) fixpoint(3);
  return result();
}

void LadderRun::take(std::uint32_t x, std::uint32_t y, std::uint8_t level, Rule rule, std::string evidence,
                     bool proposed) {
  pairBefore_[x] = y;
  pairAfter_[y] = x;
  level_[x] = level;
  rule_[x] = rule;
  evidence_[x] = std::move(evidence);
  proposed_[x] = proposed ? 1 : 0;
}

void LadderRun::drop(std::uint32_t x) {
  pairAfter_[pairBefore_[x]] = kNone;
  pairBefore_[x] = kNone;
  evidence_[x].clear();
}

bool LadderRun::compatible(std::uint32_t x, std::uint32_t y) const {
  return before_.kind(x) == after_.kind(y) || hints_.related(before_.kind(x), after_.kind(y));
}

void LadderRun::align(std::uint32_t x, std::uint32_t y) {
  std::vector<std::uint32_t> la;
  std::vector<std::uint32_t> lb;
  for (std::uint32_t c : before_.orderedChildren(x)) {
    if (pairBefore_[c] == kNone && mergedBefore_[c] == 0) la.push_back(c);
  }
  for (std::uint32_t c : after_.orderedChildren(y)) {
    if (pairAfter_[c] == kNone && mergedAfter_[c] == 0) lb.push_back(c);
  }
  if (la.empty() || lb.empty()) return;
  const std::size_t n = la.size();
  const std::size_t m = lb.size();
  auto same = [&](std::size_t i, std::size_t j) { return before_.signature(la[i]) == after_.signature(lb[j]); };
  // The positions both lists keep in order (a longest common subsequence of signatures), then each gap of the same
  // length on both sides paired by position: what a diff of the two lists calls equal or replaced one for one.
  std::vector<std::pair<std::size_t, std::size_t>> kept;
  if (n * m <= kMostCells) {
    std::vector<std::uint32_t> table((n + 1) * (m + 1), 0);
    auto at = [&](std::size_t i, std::size_t j) -> std::uint32_t& { return table[i * (m + 1) + j]; };
    for (std::size_t i = n; i-- > 0;) {
      for (std::size_t j = m; j-- > 0;) {
        at(i, j) = same(i, j) ? at(i + 1, j + 1) + 1 : std::max(at(i + 1, j), at(i, j + 1));
      }
    }
    for (std::size_t i = 0, j = 0; i < n && j < m;) {
      if (same(i, j)) {
        kept.emplace_back(i++, j++);
      } else if (at(i + 1, j) >= at(i, j + 1)) {
        ++i;
      } else {
        ++j;
      }
    }
  } else {
    std::size_t p = 0;
    while (p < n && p < m && same(p, p)) {
      kept.emplace_back(p, p);
      ++p;
    }
    std::vector<std::pair<std::size_t, std::size_t>> tail;
    for (std::size_t s = 1; s <= n - p && s <= m - p && same(n - s, m - s); ++s) tail.emplace_back(n - s, m - s);
    kept.insert(kept.end(), tail.rbegin(), tail.rend());
  }
  std::vector<std::pair<std::size_t, std::size_t>> pairs;
  std::size_t pi = 0;
  std::size_t pj = 0;
  kept.emplace_back(n, m);  // the end, so the last gap is seen
  for (const auto& [i, j] : kept) {
    if (i - pi == j - pj) {
      for (std::size_t k = 0; k < i - pi; ++k) pairs.emplace_back(pi + k, pj + k);
    }
    if (i < n) pairs.emplace_back(i, j);
    pi = i + 1;
    pj = j + 1;
  }
  const std::string evidence =
      "aligned by position and content under " + std::string(before_.key(x)) + " ~ " + std::string(after_.key(y));
  for (const auto& [i, j] : pairs) {
    const std::uint32_t c = la[i];
    const std::uint32_t d = lb[j];
    if (pairBefore_[c] != kNone || pairAfter_[d] != kNone || !compatible(c, d)) continue;
    take(c, d, 2, Rule::Aligned, evidence);
    carry(c, d, 2);  // a step's own keyed children (a frame's messages) come with it; carry ends by aligning
  }
}

void LadderRun::carry(std::uint32_t x, std::uint32_t y, std::uint8_t level) {
  // The other side's unpaired keyed children by name, so each child finds its namesakes without a scan.
  std::vector<std::pair<std::string_view, std::uint32_t>> free;
  for (std::uint32_t d : after_.keyedChildren(y)) {
    if (pairAfter_[d] == kNone && mergedAfter_[d] == 0) free.emplace_back(after_.name(d), d);
  }
  std::sort(free.begin(), free.end());
  for (std::uint32_t c : before_.keyedChildren(x)) {
    if (pairBefore_[c] != kNone || mergedBefore_[c] != 0) continue;
    const std::string_view name = before_.name(c);
    std::uint32_t only = kNone;
    std::uint32_t count = 0;
    for (auto it = std::lower_bound(free.begin(), free.end(), std::make_pair(name, std::uint32_t{0}));
         it != free.end() && it->first == name; ++it) {
      if (pairAfter_[it->second] == kNone && compatible(c, it->second)) {
        only = it->second;
        ++count;
      }
    }
    if (count != 1) continue;
    take(c, only, level, Rule::Carried,
         "same name under " + std::string(before_.key(x)) + " ~ " + std::string(after_.key(y)));
    carry(c, only, level);
  }
  align(x, y);
}

std::uint32_t LadderRun::contentRound(std::uint8_t level) {
  // (content, perspective, row): only what states something (weight 2 or more) is evidence.
  using Entry = std::tuple<std::uint64_t, std::uint8_t, std::uint32_t>;
  auto entries = [](const LadderSide& side, const std::vector<std::uint32_t>& rows) {
    std::vector<Entry> out;
    for (std::uint32_t r : rows) {
      if (side.weight(r) >= 2) {
        out.emplace_back(side.content(r), static_cast<std::uint8_t>(side.perspective(r)), r);
      }
    }
    std::sort(out.begin(), out.end(), [&side](const Entry& p, const Entry& q) {
      if (std::get<0>(p) != std::get<0>(q)) return std::get<0>(p) < std::get<0>(q);
      if (std::get<1>(p) != std::get<1>(q)) return std::get<1>(p) < std::get<1>(q);
      return side.key(std::get<2>(p)) < side.key(std::get<2>(q));
    });
    return out;
  };
  const std::vector<Entry> ea = entries(before_, unpaired(before_, pairBefore_, mergedBefore_));
  const std::vector<Entry> eb = entries(after_, unpaired(after_, pairAfter_, mergedAfter_));
  auto same = [](const Entry& p, const Entry& q) { return std::get<0>(p) == std::get<0>(q) && std::get<1>(p) == std::get<1>(q); };
  std::vector<std::pair<std::uint32_t, std::uint32_t>> unique;   // (row before, row after)
  for (std::size_t i = 0, j = 0; i < ea.size();) {
    std::size_t i2 = i;
    while (i2 < ea.size() && same(ea[i2], ea[i])) ++i2;
    while (j < eb.size() && (std::get<0>(eb[j]) < std::get<0>(ea[i]) ||
                             (std::get<0>(eb[j]) == std::get<0>(ea[i]) && std::get<1>(eb[j]) < std::get<1>(ea[i])))) {
      ++j;
    }
    std::size_t j2 = j;
    while (j2 < eb.size() && same(eb[j2], ea[i])) ++j2;
    if (i2 - i == 1 && j2 - j == 1) unique.emplace_back(std::get<2>(ea[i]), std::get<2>(eb[j]));
    i = i2;
    j = j2;
  }
  // Larger subtrees first, so a moved container carries its contents.
  std::sort(unique.begin(), unique.end(), [this](const auto& p, const auto& q) {
    if (before_.weight(p.first) != before_.weight(q.first)) return before_.weight(p.first) > before_.weight(q.first);
    return before_.key(p.first) < before_.key(q.first);
  });
  std::uint32_t made = 0;
  for (const auto& [x, y] : unique) {
    if (pairBefore_[x] != kNone || pairAfter_[y] != kNone) continue;
    const std::uint32_t w = before_.weight(x);
    take(x, y, level, Rule::Content,
         "identical content, weight " + std::to_string(w) + ", unique on both sides", w <= 3);
    carry(x, y, level);
    ++made;
  }
  return made;
}

std::uint32_t LadderRun::neighbourRound(std::uint8_t level) {
  const std::vector<std::uint32_t> ra = unpaired(before_, pairBefore_, mergedBefore_);
  const std::vector<std::uint32_t> rb = unpaired(after_, pairAfter_, mergedAfter_);
  if (ra.empty() || rb.empty()) return 0;
  NeighbourVote::Index index;
  for (std::uint32_t y : rb) {
    for (const Neighbour* nb = after_.neighboursBegin(y); nb != after_.neighboursEnd(y); ++nb) {
      if (pairAfter_[nb->other] != kNone) index.emplace_back(nb->relation, nb->direction, nb->other, y);
    }
  }
  std::sort(index.begin(), index.end());
  exec::Slots<Vote> votes(ra.size());
  executor_.forEach(ra.size(), NeighbourVote(before_, after_, hints_, pairBefore_, index, ra, votes));
  // Mutual best: of the entities that chose the same one, the one with most anchors, never on a tie.
  std::vector<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>> chosen;  // (row after, anchors, voter index)
  for (std::size_t i = 0; i < ra.size(); ++i) {
    const Vote& v = votes.at(i);
    if (v.after != Vote::kNone) chosen.emplace_back(v.after, v.anchors, static_cast<std::uint32_t>(i));
  }
  std::sort(chosen.begin(), chosen.end(), [this, &ra](const auto& p, const auto& q) {
    if (std::get<0>(p) != std::get<0>(q)) return after_.key(std::get<0>(p)) < after_.key(std::get<0>(q));
    if (std::get<1>(p) != std::get<1>(q)) return std::get<1>(p) > std::get<1>(q);
    return before_.key(ra[std::get<2>(p)]) < before_.key(ra[std::get<2>(q)]);
  });
  std::uint32_t made = 0;
  for (std::size_t g = 0; g < chosen.size();) {
    std::size_t g2 = g;
    while (g2 < chosen.size() && std::get<0>(chosen[g2]) == std::get<0>(chosen[g])) ++g2;
    const auto [y, anchors, voter] = chosen[g];
    const bool tie = g2 - g > 1 && std::get<1>(chosen[g + 1]) == anchors;
    const std::uint32_t x = ra[voter];
    g = g2;
    if (tie || pairBefore_[x] != kNone || pairAfter_[y] != kNone) continue;
    // What the pair shares, for the evidence: anchored neighbours seen from both sides.
    std::vector<std::tuple<std::string_view, char, std::uint32_t>> na;
    std::vector<std::tuple<std::string_view, char, std::uint32_t>> nb;
    for (const Neighbour* p = before_.neighboursBegin(x); p != before_.neighboursEnd(x); ++p) {
      if (pairBefore_[p->other] != kNone) na.emplace_back(p->relation, p->direction, pairBefore_[p->other]);
    }
    for (const Neighbour* p = after_.neighboursBegin(y); p != after_.neighboursEnd(y); ++p) {
      if (pairAfter_[p->other] != kNone) nb.emplace_back(p->relation, p->direction, p->other);
    }
    std::sort(na.begin(), na.end());
    na.erase(std::unique(na.begin(), na.end()), na.end());
    std::sort(nb.begin(), nb.end());
    nb.erase(std::unique(nb.begin(), nb.end()), nb.end());
    std::vector<std::tuple<std::string_view, char, std::uint32_t>> both;
    std::set_intersection(na.begin(), na.end(), nb.begin(), nb.end(), std::back_inserter(both));
    const bool sameName = before_.name(x) == after_.name(y);
    const Vote& v = votes.at(voter);
    take(x, y, level, Rule::Neighbours,
         std::to_string(both.size()) + " of " + std::to_string(std::min(na.size(), nb.size())) +
             " anchored neighbours shared" + (sameName ? "; same name" : "") + "; " +
             std::to_string(v.candidates - 1) + " other candidates",
         anchors < 2);
    carry(x, y, level);
    ++made;
  }
  return made;
}

void LadderRun::lineageRound() {
  using Entry = std::pair<std::string_view, std::uint32_t>;  // (lineage, row)
  auto entries = [](const LadderSide& side, const std::vector<std::uint32_t>& rows) {
    std::vector<Entry> out;
    for (std::uint32_t r : rows) {
      if (!side.lineage(r).empty()) out.emplace_back(side.lineage(r), r);
    }
    std::sort(out.begin(), out.end(), [&side](const Entry& p, const Entry& q) {
      return p.first != q.first ? p.first < q.first : side.key(p.second) < side.key(q.second);
    });
    return out;
  };
  const std::vector<Entry> ea = entries(before_, unpaired(before_, pairBefore_, mergedBefore_));
  const std::vector<Entry> eb = entries(after_, unpaired(after_, pairAfter_, mergedAfter_));
  std::vector<std::pair<std::uint32_t, std::uint32_t>> unique;
  for (std::size_t i = 0, j = 0; i < ea.size();) {
    std::size_t i2 = i;
    while (i2 < ea.size() && ea[i2].first == ea[i].first) ++i2;
    while (j < eb.size() && eb[j].first < ea[i].first) ++j;
    std::size_t j2 = j;
    while (j2 < eb.size() && eb[j2].first == ea[i].first) ++j2;
    if (i2 - i == 1 && j2 - j == 1) unique.emplace_back(ea[i].second, eb[j].second);
    i = i2;
    j = j2;
  }
  for (const auto& [x, y] : unique) {
    if (pairBefore_[x] != kNone || pairAfter_[y] != kNone) continue;
    take(x, y, 3, Rule::Lineage, "same lineage " + before_.lineage(x));
    carry(x, y, 3);
  }
}

std::uint32_t LadderRun::liftRound() {
  const facts::FactBase& fb = before_.facts();
  const facts::FactBase& fa = after_.facts();
  // The unpaired members after, by name then key, so each member before finds its namesakes without a scan.
  std::vector<std::pair<std::string_view, std::uint32_t>> free;
  for (std::uint32_t y : unpaired(after_, pairAfter_, mergedAfter_)) {
    if (fa.parentOf(y) != kNone) free.emplace_back(after_.name(y), y);
  }
  std::sort(free.begin(), free.end(), [this](const auto& p, const auto& q) {
    return p.first != q.first ? p.first < q.first : after_.key(p.second) < after_.key(q.second);
  });
  // Each member before whose owner is paired goes to the one namesake after whose owner its owner's partner derives
  // from; two such namesakes are a tie, and the member stays unpaired (REQ-01473-1). The hint is asked about two keys
  // of the version after only. Walked by key, so the result is the same in any order of the facts (REQ-01475-1).
  std::map<std::string_view, std::vector<std::uint32_t>> into;  // key after -> rows before, sorted by key
  for (std::uint32_t x : unpaired(before_, pairBefore_, mergedBefore_)) {
    const std::uint32_t ownerBefore = fb.parentOf(x);
    if (ownerBefore == kNone || pairBefore_[ownerBefore] == kNone) continue;
    const std::string_view child = after_.key(pairBefore_[ownerBefore]);
    const std::string_view name = before_.name(x);
    std::uint32_t only = kNone;
    std::uint32_t count = 0;
    for (auto it = std::lower_bound(free.begin(), free.end(), name,
                                    [](const auto& p, std::string_view k) { return p.first < k; });
         it != free.end() && it->first == name; ++it) {
      const std::string_view ancestor = after_.key(fa.parentOf(it->second));
      if (ancestor == child || !compatible(x, it->second) || !hints_.inheritsFrom(child, ancestor)) continue;
      only = it->second;
      ++count;
    }
    if (count == 1) into[after_.key(only)].push_back(x);
  }
  // the merges first, so a lone lift's carried children never take a row a merge holds
  std::vector<std::tuple<std::uint32_t, std::uint32_t, std::string, bool>> lone;  // (row before, row after, evidence, proposed)
  for (const auto& [key, members] : into) {
    const std::uint32_t y = after_.rowOf(key);
    bool same = true;  // every member's content is the target's: taken; else a person confirms it
    std::string owners;
    for (std::uint32_t x : members) {
      same = same && before_.content(x) == after_.content(y);
      owners += (owners.empty() ? "" : ", ") + std::string(before_.key(fb.parentOf(x)));
    }
    std::string evidence = "same name " + after_.name(y) + " moved up from " + owners + " to " +
                           std::string(after_.key(fa.parentOf(y)));
    if (members.size() == 1) {
      lone.emplace_back(members[0], y, std::move(evidence), !same);
      continue;
    }
    Merge merge{{}, {std::string(key)}, Rule::Lifted, std::move(evidence), !same};
    for (std::uint32_t x : members) {
      merge.before.emplace_back(before_.key(x));
      mergedBefore_[x] = 1;
    }
    mergedAfter_[y] = 1;
    merges_.push_back(std::move(merge));
  }
  std::uint32_t taken = 0;
  for (auto& [x, y, evidence, proposed] : lone) {
    if (pairBefore_[x] != kNone || pairAfter_[y] != kNone) continue;  // carried by an earlier lift
    take(x, y, 3, Rule::Lifted, std::move(evidence), proposed);
    carry(x, y, 3);
    ++taken;
  }
  return taken;
}

void LadderRun::fixpoint(std::uint8_t level) {
  // Content first, always: two calls in one sum run in the order the compiler likes, and MSVC's was the other (DS-1371).
  for (std::uint32_t made = 1; made > 0;) {
    made = contentRound(level);
    made += neighbourRound(level);
  }
}

std::vector<std::uint32_t> LadderRun::unpaired(const LadderSide& side, const std::vector<std::uint32_t>& pairs,
                                               const std::vector<std::uint8_t>& merged) const {
  std::vector<std::uint32_t> out;
  for (std::uint32_t r : side.entities()) {
    if (pairs[r] == kNone && merged[r] == 0 && !side.ordered(r)) out.push_back(r);  // a merge's row is taken
  }
  return out;
}

Correspondence LadderRun::result() const {
  std::vector<Pair> pairs;
  std::vector<std::string> before;
  std::vector<std::string> after;
  for (std::uint32_t x : before_.entities()) {
    if (pairBefore_[x] == kNone) {
      if (mergedBefore_[x] == 0) before.emplace_back(before_.key(x));
      continue;
    }
    pairs.push_back(Pair{std::string(before_.key(x)), std::string(after_.key(pairBefore_[x])), level_[x], rule_[x],
                         evidence_[x], proposed_[x] != 0});
  }
  for (std::uint32_t y : after_.entities()) {
    if (pairAfter_[y] == kNone && mergedAfter_[y] == 0) after.emplace_back(after_.key(y));
  }
  return Correspondence(std::move(pairs), std::move(before), std::move(after), merges_);
}

}  // namespace delta
}  // namespace core
}  // namespace drift
