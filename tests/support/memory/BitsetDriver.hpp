#ifndef DRIFT_CORE_TEST_BITSETDRIVER_HPP
#define DRIFT_CORE_TEST_BITSETDRIVER_HPP

// Two Bitsets against two std::vector<bool> (MEMORY-TEST-CATALOGUE.md section 8, the Bitset row). Operations: set,
// clear, test (ids at the word edges 0, 63, 64, size-1 drawn often), resize (either set; the other follows when an
// algebra step needs the same size), unite, intersect, subtract (with the other set and with itself), equality,
// forEach. After every step: count, a sampled test and forEach; count over the words also shows a bit set past the
// size, which must stay clear.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../Property.hpp"
#include "Failures.hpp"
#include "drift/core/memory/Bitset.hpp"

namespace drift {
namespace core {
namespace test {

class BitsetDriver {
 public:
  static constexpr const char* name = "Bitset";
  static void failAt(std::size_t nth) { failBlockAt(nth); }
  enum Kind : std::uint8_t { kSet, kClear, kTest, kResize, kUnite, kIntersect, kSubtract, kSelf, kEqual, kCopy, kMove, kKinds };

  BitsetDriver() {
    for (int i = 0; i < 2; ++i) sets_[i] = std::make_unique<memory::Bitset>(0);
  }

  Step draw(Rng& rng) {
    static const Kind weights[] = {kSet, kSet, kSet, kSet, kClear, kClear, kTest, kTest, kResize,
                                   kUnite, kIntersect, kSubtract, kSelf, kEqual, kCopy, kMove};
    return Step{static_cast<std::uint8_t>(weights[rng() % (sizeof weights / sizeof weights[0])]), rng(), rng(), rng()};
  }

  void apply(const Step& s) {
    const int i = static_cast<int>(s.a & 1);
    memory::Bitset& b = *sets_[i];
    std::vector<bool>& m = models_[i];
    switch (s.kind % kKinds) {
      case kSet:
        if (!m.empty()) { const std::uint32_t id = pick(s.b, m.size()); b.set(id); m[id] = true; }
        break;
      case kClear:
        if (!m.empty()) { const std::uint32_t id = pick(s.b, m.size()); b.clear(id); m[id] = false; }
        break;
      case kTest:
        if (!m.empty()) { const std::uint32_t id = pick(s.b, m.size());
          if (b.test(id) != m[id]) throw Mismatch("test(" + std::to_string(id) + ") differs from the model"); }
        break;
      case kResize: {
        const std::uint64_t r = s.b % 8;  // sizes at the word edges, and larger
        const std::uint32_t bits = r == 0 ? 0 : r == 1 ? 63 : r == 2 ? 64 : r == 3 ? 65 : static_cast<std::uint32_t>(s.b / 8 % 1000);
        b.resize(bits);
        m.assign(bits, false);
        break;
      }
      case kUnite: case kIntersect: case kSubtract: {
        sameSize(i);
        const memory::Bitset& o = *sets_[1 - i];
        const std::vector<bool>& om = models_[1 - i];
        for (std::size_t k = 0; k < m.size(); ++k)
          m[k] = s.kind % kKinds == kUnite ? (m[k] || om[k]) : s.kind % kKinds == kIntersect ? (m[k] && om[k]) : (m[k] && !om[k]);
        if (s.kind % kKinds == kUnite) b.unite(o);
        else if (s.kind % kKinds == kIntersect) b.intersect(o);
        else b.subtract(o);
        break;
      }
      case kSelf: {  // with itself: unite and intersect change nothing, subtract empties it
        const std::uint64_t op = s.b % 3;
        if (op == 0) b.unite(b);
        else if (op == 1) b.intersect(b);
        else { b.subtract(b); m.assign(m.size(), false); }
        break;
      }
      case kEqual: {
        const bool expected = models_[0] == models_[1];
        if ((*sets_[0] == *sets_[1]) != expected) throw Mismatch("equality differs from the models'");
        break;
      }
      case kCopy:  // into the other set, by construction or by assignment: a set of its own from then on (REQ-00561-1)
        if (s.b % 2 == 0) sets_[1 - i] = std::make_unique<memory::Bitset>(b);
        else *sets_[1 - i] = b;
        models_[1 - i] = m;
        if (!(*sets_[1 - i] == b)) throw Mismatch("a copy is not equal to its source");
        break;
      case kMove:  // into the other set: it takes the members, the source is empty at size 0 and usable (CST-00052-1)
        if (s.b % 2 == 0) sets_[1 - i] = std::make_unique<memory::Bitset>(std::move(b));
        else *sets_[1 - i] = std::move(b);
        models_[1 - i] = m;
        m.clear();
        break;
    }
    check(0, s.c);
    check(1, s.c >> 1);
  }

  void verify() {
    for (int i = 0; i < 2; ++i) {
      for (std::uint32_t id = 0; id < models_[i].size(); ++id)
        if (sets_[i]->test(id) != models_[i][id]) throw Mismatch("test(" + std::to_string(id) + ") differs from the model");
      check(i, 0);
    }
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"set", "clear", "test", "resize", "unite", "intersect", "subtract", "self", "equal", "copy", "move"};
    return std::string(names[s.kind % kKinds]) + " set" + std::to_string(s.a & 1) + " " + std::to_string(s.b);
  }

 private:
  /// An id, at a word edge half the time.
  static std::uint32_t pick(std::uint64_t r, std::size_t size) {
    static const std::uint64_t edges[] = {0, 63, 64, 127, 128};
    if (r % 2 == 0) {
      const std::uint64_t e = edges[(r >> 1) % 5];
      return static_cast<std::uint32_t>(e < size ? e : size - 1);
    }
    return static_cast<std::uint32_t>((r >> 1) % size);
  }

  void sameSize(int i) {
    // an algebra step needs two sets of one size (another size is misuse, a death test): the other follows
    if (models_[1 - i].size() == models_[i].size()) return;
    sets_[1 - i]->resize(static_cast<std::uint32_t>(models_[i].size()));
    models_[1 - i].assign(models_[i].size(), false);
  }

  void check(int i, std::uint64_t r) const {
    const memory::Bitset& b = *sets_[i];
    const std::vector<bool>& m = models_[i];
    if (b.size() != m.size()) throw Mismatch("size differs from the model");
    std::uint32_t count = 0;
    for (bool x : m) count += x ? 1u : 0u;
    // count() reads whole words: a bit left set past the size shows here (the tail stays clear)
    if (b.count() != count) throw Mismatch("count " + std::to_string(b.count()) + ", the model " + std::to_string(count) + ": a bit past the size, or a lost one");
    if (!m.empty()) { const std::uint32_t id = pick(r, m.size());
      if (b.test(id) != m[id]) throw Mismatch("test(" + std::to_string(id) + ") differs from the model"); }
    if (r % 16 == 0) {  // forEach: every member once, ascending
      std::vector<std::uint32_t> seen;
      b.forEach([&](std::uint32_t id) { seen.push_back(id); });
      std::vector<std::uint32_t> expected;
      for (std::uint32_t id = 0; id < m.size(); ++id) if (m[id]) expected.push_back(id);
      if (seen != expected) throw Mismatch("forEach did not visit every member once, ascending");
    }
  }

  std::unique_ptr<memory::Bitset> sets_[2];
  std::vector<bool> models_[2];
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_BITSETDRIVER_HPP
