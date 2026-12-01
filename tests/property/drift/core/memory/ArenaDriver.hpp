#ifndef DRIFT_CORE_TEST_ARENADRIVER_HPP
#define DRIFT_CORE_TEST_ARENADRIVER_HPP

// Arena against its model (MEMORY-TEST-CATALOGUE.md §8, the Arena row): the live allocations as intervals with their
// bytes, and the marks. Operations: allocate (size 0..4 KiB, alignment 1..64), write, mark, rewind (to a live mark; to
// one ahead, which must throw and change nothing), reset, trim (after a reset; otherwise it must throw and change
// nothing), a pmr vector grown on the arena and checked, a fresh small arena. Live intervals never overlap, each is aligned, its bytes
// intact; inUse and highWater bound what the model holds.

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../../../support/Property.hpp"
#include "drift/core/memory/Arena.hpp"

namespace drift {
namespace core {
namespace test {

class ArenaDriver {
 public:
  static constexpr const char* name = "Arena";
  enum Kind : std::uint8_t { kAllocate, kWrite, kMark, kRewind, kRewindAhead, kReset, kTrim, kVector, kFresh, kKinds };

  ArenaDriver() : arenaOwned_(std::make_unique<memory::Arena>(256)) {}  // the smallest first chunk: chunks open early

  Step draw(Rng& rng) {
    if (rng() % 64 == 0) return Step{kFresh, rng(), rng(), rng()};  // reset keeps every chunk: start small again
    static const Kind weights[] = {kAllocate, kAllocate, kAllocate, kAllocate, kAllocate, kWrite, kWrite, kWrite,
                                   kMark, kMark, kRewind, kRewind, kRewindAhead, kReset, kTrim, kVector};
    return Step{static_cast<std::uint8_t>(weights[rng() % (sizeof weights / sizeof weights[0])]), rng(), rng(), rng()};
  }

  void apply(const Step& s) {
    switch (s.kind % kKinds) {
      case kAllocate: allocate(s); break;
      case kWrite:
        if (live_.empty()) break;
        { Live& l = live_[s.a % live_.size()];
          if (l.bytes.empty()) break;
          const std::size_t at = s.b % l.bytes.size();
          l.bytes[at] = static_cast<unsigned char>(s.c);
          static_cast<unsigned char*>(l.p)[at] = static_cast<unsigned char>(s.c); }
        break;
      case kMark: marks_.push_back({arena().mark(), live_.size()}); break;
      case kRewind:
        if (marks_.empty()) break;
        { const std::size_t i = s.a % marks_.size();
          arena().rewind(marks_[i].mark);
          live_.resize(marks_[i].live);
          marks_.resize(i + 1); }
        break;
      case kRewindAhead: refused([&] {
          memory::ArenaMark ahead = arena().mark();
          ahead.used += 1;
          arena().rewind(ahead);
        }, "a rewind to a mark ahead of the arena");
        break;
      case kReset:
        arena().reset();
        live_.clear();
        marks_.clear();
        break;
      case kTrim:
        if (arena().mark().chunk == 0) {
          arena().trim();
          if (arena().chunks() != 1) throw Mismatch("a trim that kept more than the first chunk");
        } else {
          refused([&] { arena().trim(); }, "a trim with a later chunk in use");
        }
        break;
      case kVector: vector(s); break;
      case kFresh:
        live_.clear();
        marks_.clear();
        arenaOwned_ = std::make_unique<memory::Arena>(s.a % 1024);
        break;
    }
    checkCounters();
    if (!live_.empty()) check(live_[s.c % live_.size()]);
  }

  void verify() {
    checkCounters();
    std::vector<const Live*> sorted;
    for (const Live& l : live_) {
      check(l);
      if (!l.bytes.empty()) sorted.push_back(&l);
    }
    std::sort(sorted.begin(), sorted.end(), [](const Live* x, const Live* y) { return x->p < y->p; });
    for (std::size_t i = 1; i < sorted.size(); ++i)
      if (static_cast<const char*>(sorted[i - 1]->p) + sorted[i - 1]->bytes.size() > static_cast<const char*>(sorted[i]->p))
        throw Mismatch("two live allocations overlap");
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"allocate", "write", "mark", "rewind", "rewind-ahead", "reset", "trim", "vector", "fresh"};
    return std::string(names[s.kind % kKinds]) + " " + std::to_string(s.a) + " " + std::to_string(s.b);
  }

 private:
  struct Live {
    void* p;
    std::size_t alignment;
    std::vector<unsigned char> bytes;
  };
  struct Mark {
    memory::ArenaMark mark;
    std::size_t live;
  };

  void allocate(const Step& s) {
    const std::size_t alignment = std::size_t{1} << (s.a % 7);  // 1 .. 64
    const std::uint64_t r = s.b % 100;
    const std::size_t bytes = r < 3 ? 0 : r < 85 ? 1 + s.b % 64 : 1 + s.b % 4096;  // beyond a chunk now and then
    void* p = arena().allocate(bytes ? bytes : 1, alignment);
    if (reinterpret_cast<std::uintptr_t>(p) % alignment != 0) throw Mismatch("an allocation not aligned as asked");
    Live l{p, alignment, std::vector<unsigned char>(bytes ? bytes : 1)};
    for (std::size_t i = 0; i < l.bytes.size(); ++i) l.bytes[i] = static_cast<unsigned char>((s.c >> (i % 8)) + i);
    std::memcpy(p, l.bytes.data(), l.bytes.size());
    live_.push_back(std::move(l));
  }

  void vector(const Step& s) {
    // a pmr container on the arena: the memory it is handed never moves, so what it holds reads back whole (L6)
    std::pmr::vector<std::uint64_t> v(&arena());
    const std::size_t n = 1 + s.a % 300;
    for (std::size_t i = 0; i < n; ++i) v.push_back(s.b + i);
    for (std::size_t i = 0; i < n; ++i)
      if (v[i] != s.b + i) throw Mismatch("a pmr vector on the arena lost a value");
    // its storage stays handed out (the arena gives nothing back alone): every buffer it took is in use, not tracked
  }

  template <class F>
  void refused(F f, const char* what) {
    const memory::ArenaMark before = arena().mark();
    const std::size_t chunks = arena().chunks();
    const std::size_t inUse = arena().inUse();
    bool threw = false;
    try {
      f();
    } catch (const std::logic_error&) {
      threw = true;
    }
    if (!threw) throw Mismatch(std::string(what) + " did not throw");
    const memory::ArenaMark after = arena().mark();
    if (after.chunk != before.chunk || after.used != before.used || arena().chunks() != chunks || arena().inUse() != inUse)
      throw Mismatch(std::string(what) + " was refused but changed the arena");
  }

  void checkCounters() {
    std::size_t held = 0;
    for (const Live& l : live_) held += l.bytes.size();
    if (arena().inUse() < held) throw Mismatch("in use below the bytes the model holds");
    if (arena().highWater() < arena().inUse()) throw Mismatch("a high water below what is in use");
    if (arena().chunks() < 1) throw Mismatch("an arena with no chunk");
  }

  void check(const Live& l) const {
    if (std::memcmp(l.p, l.bytes.data(), l.bytes.size()) != 0) throw Mismatch("a live allocation's bytes changed");
  }

  memory::Arena& arena() { return *arenaOwned_; }
  const memory::Arena& arena() const { return *arenaOwned_; }
  std::unique_ptr<memory::Arena> arenaOwned_;  // an Arena is neither copied nor moved: a fresh one is a new object
  std::vector<Live> live_;
  std::vector<Mark> marks_;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_ARENADRIVER_HPP
