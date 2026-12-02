#ifndef DRIFT_CORE_TEST_CSRDRIVER_HPP
#define DRIFT_CORE_TEST_CSRDRIVER_HPP

// Csr against a list of lists (MEMORY-TEST-CATALOGUE.md section 8, the Csr row). Each step builds a random relation
// (none, one node, nodes with no edges, everything to one node, self-loops, many edges per node), forward or reversed
// (the columns swapped), on the same Csr, smaller or larger than the last, now and then after a reset or on a fresh
// small Csr, and a build refused for a pair past the nodes. Every node's targets are compared with the model's list, in the order the pairs were given.

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "../Property.hpp"
#include "Failures.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"

namespace drift {
namespace core {
namespace test {

class CsrDriver {
 public:
  static constexpr const char* name = "Csr";
  static void failAt(std::size_t nth) { failBlockAt(nth); }
  enum Kind : std::uint8_t { kBuild, kBuildReversed, kReset, kFresh, kBadPair, kOneColumn, kTwoLengths, kCopy, kMove, kKinds };

  CsrDriver() : csr_(std::make_unique<memory::Csr>(1, 1)) {}

  Step draw(Rng& rng) {
    const std::uint64_t r = rng() % 40;
    const Kind k = r < 13 ? kBuild : r < 26 ? kBuildReversed : r < 28 ? kReset : r < 30 ? kFresh : r < 32 ? kBadPair
                 : r < 35 ? kOneColumn : r < 36 ? kTwoLengths : r < 38 ? kCopy : kMove;
    return Step{static_cast<std::uint8_t>(k), rng(), rng(), rng()};
  }

  void apply(const Step& s) {
    switch (s.kind % kKinds) {
      case kBuild: build(s, false); break;
      case kBuildReversed: build(s, true); break;
      case kReset:
        csr_->reset();
        lists_.clear();
        if (csr_->nodes() != 0 || csr_->edges() != 0) throw Mismatch("a reset Csr still has nodes or edges");
        return;
      case kFresh:
        csr_ = std::make_unique<memory::Csr>(1 + s.a % 8, 1 + s.b % 16);
        lists_.clear();
        return;
      case kBadPair: {
        // bad input, not misuse: a pair from past the nodes throws std::invalid_argument in every build and the last build stays (D1, E4)
        const std::uint32_t nodes = static_cast<std::uint32_t>(s.a % 50);
        memory::Column<std::uint32_t> from(1), to(1);
        for (std::uint64_t i = 0, n = s.b % 20; i < n; ++i) {
          from.push(static_cast<std::uint32_t>((s.c + i) % (nodes ? nodes : 1)));
          to.push(static_cast<std::uint32_t>(i));
        }
        from.push(nodes + static_cast<std::uint32_t>(s.c % 3));  // the one past the nodes, last: all before it are fine
        to.push(0);
        bool threw = false;
        try {
          csr_->build(nodes, from, to);
        } catch (const std::invalid_argument&) {  // the Owner: bad input throws invalid_argument
          threw = true;
        }
        if (!threw) throw Mismatch("a pair past the nodes was not refused");
        verify();  // the last build, whole
        return;
      }
      case kOneColumn: {
        // one column as both ends (AL11): every pair a self-loop
        const std::uint32_t nodes = static_cast<std::uint32_t>(1 + s.a % 100);
        memory::Column<std::uint32_t> ends(1);
        Rng pick(s.c);
        for (std::uint64_t i = 0, n = s.b % 300; i < n; ++i) ends.push(static_cast<std::uint32_t>(pick() % nodes));
        csr_->build(nodes, ends, ends);
        lists_.assign(nodes, {});
        for (std::uint32_t i = 0; i < ends.size(); ++i) lists_[ends[i]].push_back(ends[i]);
        verify();
        return;
      }
      case kTwoLengths: {
        // columns of two lengths: refused in every build, the last build stays (REQ-00551-1)
        memory::Column<std::uint32_t> from(1), to(1);
        for (std::uint64_t i = 0, n = s.b % 10; i < n; ++i) from.push(0);
        for (std::uint64_t i = 0, n = s.b % 10 + 1 + s.c % 5; i < n; ++i) to.push(0);
        bool threw = false;
        try {
          csr_->build(1, from, to);
        } catch (const std::invalid_argument&) {
          threw = true;
        }
        if (!threw) throw Mismatch("columns of two lengths were not refused");
        verify();
        return;
      }
      case kCopy: {
        // a copy answers the same and is a Csr of its own: a build of the source leaves it as it was
        auto copy = std::make_unique<memory::Csr>(*csr_);
        csr_.swap(copy);
        verify();
        csr_.swap(copy);
        copy->reset();  // the copy changes; the source does not notice
        verify();
        return;
      }
      case kMove: {
        // the target answers the last build; the source is empty and usable (CST-00052-1)
        // the target is the one under test before the source is probed: a block failure in the probe leaves it whole
        std::unique_ptr<memory::Csr> source = std::move(csr_);
        csr_ = std::make_unique<memory::Csr>(std::move(*source));
        if (source->nodes() != 0 || source->edges() != 0) throw Mismatch("a moved-from Csr still has nodes or edges");
        memory::Column<std::uint32_t> one(1);
        one.push(0);
        source->build(1, one, one);
        if (source->targets(0).size() != 1) throw Mismatch("a moved-from Csr is not usable");
        verify();
        return;
      }
    }
  }

  void verify() {
    const memory::Csr& c = *csr_;
    if (c.nodes() != lists_.size()) throw Mismatch("nodes " + std::to_string(c.nodes()) + ", the model " + std::to_string(lists_.size()));
    std::size_t edges = 0;
    for (std::uint32_t n = 0; n < lists_.size(); ++n) {
      const auto r = c.targets(n);
      const std::vector<std::uint32_t> got(r.begin(), r.end());
      if (got != lists_[n]) throw Mismatch("node " + std::to_string(n) + "'s targets differ from the model's list");
      if (r.size() != lists_[n].size() || r.empty() != lists_[n].empty()) throw Mismatch("a range's size or empty is wrong");
      // consecutive nodes' targets are adjacent ranges of one block
      if (n + 1 < lists_.size() && r.end() != c.targets(n + 1).begin()) throw Mismatch("two nodes' ranges are not adjacent");
      edges += lists_[n].size();
    }
    if (c.edges() != edges) throw Mismatch("edges " + std::to_string(c.edges()) + ", the model " + std::to_string(edges));
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"build", "build-reversed", "reset", "fresh", "bad-pair", "one-column", "two-lengths", "copy", "move"};
    return std::string(names[s.kind % kKinds]) + " " + std::to_string(s.a) + " " + std::to_string(s.b);
  }

 private:
  void build(const Step& s, bool reversed) {
    const std::uint64_t shape = s.a % 16;
    const std::uint32_t nodes = shape == 0 ? 0 : shape == 1 ? 1 : static_cast<std::uint32_t>(1 + s.a / 16 % 300);
    const std::size_t pairs = nodes == 0 ? 0 : static_cast<std::size_t>(s.b % (shape < 4 ? 4 : 2000));
    memory::Column<std::uint32_t> from(1), to(1);
    Rng pick(s.c);
    for (std::size_t i = 0; i < pairs; ++i) {
      std::uint32_t a = static_cast<std::uint32_t>(pick() % nodes);
      std::uint32_t b = shape == 2 ? 0 : shape == 3 ? a : static_cast<std::uint32_t>(pick() % nodes);  // all to one; self-loops
      if (shape == 4 && a % 3 == 0) a = static_cast<std::uint32_t>(nodes - 1);  // nodes with none, one with many
      from.push(a);
      to.push(b);
    }
    // the reverse relation is the same pairs with the columns swapped
    const memory::Column<std::uint32_t>& f = reversed ? to : from;
    const memory::Column<std::uint32_t>& t = reversed ? from : to;
    csr_->build(nodes, f, t);
    lists_.assign(nodes, {});
    for (std::uint32_t i = 0; i < f.size(); ++i) lists_[f[i]].push_back(t[i]);
    verify();  // a build is the whole state: compare it all, every time
  }

  std::unique_ptr<memory::Csr> csr_;
  std::vector<std::vector<std::uint32_t>> lists_;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_CSRDRIVER_HPP
