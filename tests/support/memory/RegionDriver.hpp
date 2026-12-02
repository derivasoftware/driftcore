#ifndef DRIFT_CORE_TEST_REGIONDRIVER_HPP
#define DRIFT_CORE_TEST_REGIONDRIVER_HPP

// Region against its model (MEMORY-TEST-CATALOGUE.md §8, the Region row): live allocations with the values written
// into them, marks with how many allocations each covered. Operations: allocate (four types, zero and larger counts),
// write, mark, rewind (to a live mark; to one already passed, which must throw and change nothing), reset, copy, move, a fresh small region.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../Property.hpp"
#include "Failures.hpp"
#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace test {

/// A type a Region holds whose alignment is the block's, the strictest a Region promises.
struct alignas(16) Wide {
  std::uint64_t low;
  std::uint64_t high;
};

class RegionDriver {
 public:
  static constexpr const char* name = "Region";
  static void failAt(std::size_t nth) { failBlockAt(nth); }
  enum Kind : std::uint8_t { kAllocate, kWrite, kMark, kRewind, kReset, kCopy, kMove, kFresh, kKinds };

  RegionDriver() : region_(std::make_unique<memory::Region>(64)) {}  // small: it relocates early and often

  Step draw(Rng& rng) {
    Step s;
    if (rng() % 64 == 0) return Step{kFresh, rng(), rng(), rng()};  // small again: reset keeps the block, so relocations would stop
    const std::uint64_t roll = rng() % 100;
    s.kind = roll < 45 ? kAllocate : roll < 70 ? kWrite : roll < 78 ? kMark : roll < 88 ? kRewind
             : roll < 92 ? kReset : roll < 96 ? kCopy : kMove;
    s.a = rng();
    s.b = rng();
    s.c = rng();
    return s;
  }

  void apply(const Step& s) {
    switch (s.kind % kKinds) {
      case kAllocate: allocate(s); break;
      case kWrite: write(s); break;
      case kMark: marks_.push_back({region_->mark(), live_.size()}); break;
      case kRewind: rewind(s); break;
      case kReset:
        region_->reset();
        live_.clear();
        marks_.clear();
        break;
      case kCopy:  // the copy carries on, as a new region (REQ-00380-2): relocations start at zero, high water its use
        region_ = std::make_unique<memory::Region>(*region_);
        if (region_->relocations() != 0) throw Mismatch("a copy's relocations do not start at zero");
        if (region_->highWater() != region_->used()) throw Mismatch("a copy's high water is not its use");
        relocations_ = 0;
        break;
      case kMove: {  // the target carries on; the source is empty and usable (R1, R2, L17)
        std::unique_ptr<memory::Region> source = std::move(region_);
        region_ = std::make_unique<memory::Region>(std::move(*source));
        if (source->used() != 0) throw Mismatch("a moved-from region still uses bytes");
        const std::uint32_t at = source->allocate<std::uint64_t>(1).bytes;
        if (source->used() < at + sizeof(std::uint64_t)) throw Mismatch("a moved-from region does not allocate");
        break;
      }
      case kFresh:
        region_ = std::make_unique<memory::Region>(s.a % 128);
        live_.clear();
        marks_.clear();
        relocations_ = 0;
        break;
    }
    checkCounters();
    // a sample each step, so a long run stays linear; verify() reads every byte
    if (!live_.empty()) check(live_[s.c % live_.size()]);
  }

  void verify() {
    checkCounters();
    for (const Live& l : live_) check(l);
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"allocate", "write", "mark", "rewind", "reset", "copy", "move", "fresh"};
    return std::string(names[s.kind % kKinds]) + " " + std::to_string(s.a) + " " + std::to_string(s.b);
  }

 private:
  /// One allocation the model keeps: where, of which type, how many, and the bytes written into it.
  struct Live {
    std::uint32_t offset;
    int type;
    std::size_t count;
    std::vector<unsigned char> bytes;
  };
  struct Mark {
    std::uint32_t mark;
    std::size_t live;  ///< how many allocations it covered
  };
  static std::size_t sizeOf(int type) { return type == 0 ? 1 : type == 1 ? 4 : type == 2 ? 8 : sizeof(Wide); }
  static std::size_t alignOf(int type) { return type == 0 ? 1 : type == 1 ? 4 : type == 2 ? 8 : alignof(Wide); }

  template <class T>
  std::uint32_t place(std::size_t n) {
    return region_->allocate<T>(n).bytes;
  }

  void allocate(const Step& s) {
    const int type = static_cast<int>(s.a % 4);
    // mostly small, sometimes none, sometimes larger than the block (a relocation)
    const std::uint64_t r = s.b % 100;
    const std::size_t n = r < 5 ? 0 : r < 90 ? 1 + s.b % 16 : 1 + s.b % 512;
    const std::size_t relocationsBefore = region_->relocations();
    const std::uint32_t offset = type == 0 ? place<std::uint8_t>(n)
                                 : type == 1 ? place<std::uint32_t>(n)
                                 : type == 2 ? place<std::uint64_t>(n)
                                             : place<Wide>(n);
    if (n == 0) return;  // a zero-size allocation's offset is the design's to state (LM3): not followed here
    if (offset % alignOf(type) != 0) throw Mismatch("an offset not aligned for its type: " + std::to_string(offset));
    if (reinterpret_cast<std::uintptr_t>(region_->data() + offset) % alignOf(type) != 0)
      throw Mismatch("an address not aligned for its type");
    if (offset + sizeOf(type) * n > region_->used()) throw Mismatch("an allocation past what the region says it used");
    // a new place reads as zeros, after a rewind or a reset too (D4)
    for (std::size_t i = 0; i < sizeOf(type) * n; ++i)
      if (region_->data()[offset + i] != std::byte{0}) throw Mismatch("a new place is not zero at byte " + std::to_string(i));
    Live l{offset, type, n, std::vector<unsigned char>(sizeOf(type) * n)};
    for (std::size_t i = 0; i < l.bytes.size(); ++i) l.bytes[i] = static_cast<unsigned char>(s.c >> (8 * (i % 8)) ^ i);
    std::memcpy(const_cast<std::byte*>(region_->data()) + offset, l.bytes.data(), l.bytes.size());
    // what was live before a relocation reads the same after it (offsets survive a move of the block, L2)
    if (region_->relocations() != relocationsBefore)
      for (const Live& old : live_) check(old);
    live_.push_back(std::move(l));
  }

  void write(const Step& s) {
    if (live_.empty()) return;
    Live& l = live_[s.a % live_.size()];
    const std::size_t at = s.b % l.bytes.size();
    l.bytes[at] = static_cast<unsigned char>(s.c);
    const_cast<std::byte*>(region_->data())[l.offset + at] = static_cast<std::byte>(s.c & 0xFF);
  }

  void rewind(const Step& s) {
    if (marks_.empty()) return;
    const std::size_t i = s.a % marks_.size();
    region_->rewind(marks_[i].mark);
    live_.resize(marks_[i].live);  // what came after the mark is given back
    marks_.resize(i + 1);          // the marks after it are passed
    if (region_->used() != marks_[i].mark) throw Mismatch("a rewind that did not end at its mark");
  }

  void checkCounters() {
    if (region_->used() > region_->capacity()) throw Mismatch("used beyond capacity");
    if (region_->highWater() < region_->used()) throw Mismatch("a high water below what is used");
    if (region_->relocations() < relocations_) throw Mismatch("relocations went down");
    relocations_ = region_->relocations();
  }

  void check(const Live& l) const {
    if (std::memcmp(region_->data() + l.offset, l.bytes.data(), l.bytes.size()) != 0)
      throw Mismatch("the bytes at offset " + std::to_string(l.offset) + " are not what was written");
  }

  std::unique_ptr<memory::Region> region_;
  std::vector<Live> live_;
  std::vector<Mark> marks_;
  std::size_t relocations_ = 0;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_REGIONDRIVER_HPP
