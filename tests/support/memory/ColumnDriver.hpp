#ifndef DRIFT_CORE_TEST_COLUMNDRIVER_HPP
#define DRIFT_CORE_TEST_COLUMNDRIVER_HPP

// Column against std::vector (MEMORY-TEST-CATALOGUE.md §8, the Column row). Operations: push (a new value, or one of
// its own rows: AL1, the self-row push of !52), append n copies (of a new value or an own row), append a range (from
// outside, or rows of its own: AL2), write a row, reset, copy, move, a fresh small column, reserve and truncate
// (REQ-00530-1, REQ-00531-1). Contents compared after every step.

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../Property.hpp"
#include "Failures.hpp"
#include "drift/core/memory/Column.hpp"

namespace drift {
namespace core {
namespace test {

/// A row wider than a word, so a torn copy shows.
struct Row {
  std::uint64_t a;
  std::uint32_t b;
  std::uint32_t c;
  bool operator==(const Row& o) const { return a == o.a && b == o.b && c == o.c; }
};

class ColumnDriver {
 public:
  static constexpr const char* name = "Column";
  static void failAt(std::size_t nth) { failBlockAt(nth); }
  enum Kind : std::uint8_t { kPush, kPushOwn, kFill, kFillOwn, kAppend, kAppendOwn, kWrite, kReset, kCopy, kMove, kFresh, kReserve, kTruncate, kKinds };

  ColumnDriver() : column_(std::make_unique<memory::Column<Row>>(2)) {}  // small: it relocates early and often

  Step draw(Rng& rng) {
    static const Kind weights[] = {kPush, kPush, kPush, kPush, kPushOwn, kPushOwn, kFill, kFillOwn, kAppend, kAppend,
                                   kAppendOwn, kAppendOwn, kWrite, kWrite, kWrite, kReset, kCopy, kMove, kReserve, kTruncate, kTruncate};
    // at the relocation edge (a full block), an argument of its own is where a stale read hides: aim there (L1, AL1)
    if (!model_.empty() && column_->size() == column_->capacityRows() && rng() % 2 == 0) {
      static const Kind own[] = {kPushOwn, kFillOwn, kAppendOwn};
      return Step{static_cast<std::uint8_t>(own[rng() % 3]), rng(), rng(), rng()};
    }
    if (rng() % 64 == 0) return Step{kFresh, rng(), rng(), rng()};  // small again, so relocations keep coming
    return Step{static_cast<std::uint8_t>(weights[rng() % (sizeof weights / sizeof weights[0])]), rng(), rng(), rng()};
  }

  void apply(const Step& s) {
    memory::Column<Row>& c = *column_;
    const std::size_t relocations = c.relocations();
    switch (s.kind % kKinds) {
      case kPush: { const std::uint32_t got = c.push(row(s.a)); same(got, push(row(s.a))); } break;
      case kPushOwn:
        if (model_.empty()) return;
        { const std::uint32_t own = static_cast<std::uint32_t>(s.a % model_.size());
          const Row v = model_[own];
          const std::uint32_t got = c.push(c[own]);
          same(got, push(v)); }
        break;
      case kFill: fill(c, 1 + s.b % 40, row(s.a)); break;
      case kFillOwn:
        if (model_.empty()) return;
        { const std::uint32_t own = static_cast<std::uint32_t>(s.a % model_.size());
          const std::size_t n = 1 + s.b % 40;
          const Row v = model_[own];
          same(c.append(n, c[own]), static_cast<std::uint32_t>(model_.size()));
          model_.insert(model_.end(), n, v); }
        break;
      case kAppend: {
        std::vector<Row> outside(s.b % 50);
        for (std::size_t i = 0; i < outside.size(); ++i) outside[i] = row(s.a + i);
        same(c.append(outside.data(), outside.size()), static_cast<std::uint32_t>(model_.size()));
        model_.insert(model_.end(), outside.begin(), outside.end());
        break;
      }
      case kAppendOwn: {
        // rows of its own, wholly inside what it holds: the call reads them before its block can move
        if (model_.empty()) return;
        const std::size_t from = s.a % model_.size();
        const std::size_t n = 1 + s.b % (model_.size() - from);
        const std::vector<Row> copy(model_.begin() + static_cast<std::ptrdiff_t>(from),
                                    model_.begin() + static_cast<std::ptrdiff_t>(from + n));
        same(c.append(c.data() + from, n), static_cast<std::uint32_t>(model_.size()));
        model_.insert(model_.end(), copy.begin(), copy.end());
        break;
      }
      case kWrite:
        if (model_.empty()) return;
        { const std::uint32_t at = static_cast<std::uint32_t>(s.a % model_.size());
          model_[at] = row(s.b);
          c[at] = row(s.b); }
        break;
      case kReset:
        c.reset();
        model_.clear();
        break;
      case kCopy:  // the copy carries on, with its region's counters started afresh (REQ-00380-1)
        column_ = std::make_unique<memory::Column<Row>>(*column_);
        if (column_->relocations() != 0) throw Mismatch("a copy's relocations do not start at zero");
        break;
      case kMove: {
        const Row* before = c.data();
        std::unique_ptr<memory::Column<Row>> source = std::move(column_);
        column_ = std::make_unique<memory::Column<Row>>(std::move(*source));
        // the target keeps the source's block (pointers stay valid there); the source is empty and usable (R1, L17)
        if (!model_.empty() && column_->data() != before) throw Mismatch("a moved column's rows changed place");
        if (source->size() != 0 || !source->empty()) throw Mismatch("a moved-from column still has rows");
        if (source->push(row(s.b)) != 0 || !((*source)[0] == row(s.b))) throw Mismatch("a moved-from column is not usable");
        break;
      }
      case kFresh:
        column_ = std::make_unique<memory::Column<Row>>(1 + s.a % 4);
        model_.clear();
        break;
      case kReserve: {
        // one growth at most, the rows kept; a reserve within the capacity moves nothing (REQ-00530-1)
        const std::size_t rows = c.size() + s.b % 200;
        const std::size_t capacity = c.capacityRows();
        const Row* before = c.data();
        c.reserve(rows);
        if (c.capacityRows() < rows) throw Mismatch("a reserve left less room than asked");
        if (c.relocations() > relocations + 1) throw Mismatch("a reserve grew more than once");
        if (rows <= capacity && (c.data() != before || c.relocations() != relocations))
          throw Mismatch("a reserve within the capacity moved the block");
        break;
      }
      case kTruncate: {
        // the rows below the cut and the block stay where they were (REQ-00531-1)
        const std::uint32_t keep = static_cast<std::uint32_t>(s.a % (model_.size() + 1));
        const std::size_t capacity = c.capacityRows();
        const Row* before = c.data();
        c.truncate(keep);
        model_.resize(keep);
        if (c.capacityRows() != capacity || c.data() != before) throw Mismatch("a truncate moved or resized the block");
        break;
      }
    }
    const memory::Column<Row>& now = *column_;
    if (now.size() != model_.size()) throw Mismatch("size " + std::to_string(now.size()) + ", the model " + std::to_string(model_.size()));
    if (now.empty() != model_.empty()) throw Mismatch("empty() disagrees with size()");
    if (now.capacityRows() < now.size()) throw Mismatch("fewer rows of capacity than rows");
    if (now.highWaterRows() < now.size()) throw Mismatch("a high water below the rows held");
    if (s.kind % kKinds != kCopy && s.kind % kKinds != kMove && s.kind % kKinds != kFresh && now.relocations() < relocations)
      throw Mismatch("relocations went down");
    if (!model_.empty()) {  // a sample each step; verify() reads every row
      const std::uint32_t at = static_cast<std::uint32_t>(s.c % model_.size());
      if (!(now[at] == model_[at])) throw Mismatch("row " + std::to_string(at) + " differs from the model");
    }
  }

  void verify() {
    for (std::uint32_t i = 0; i < model_.size(); ++i)
      if (!((*column_)[i] == model_[i])) throw Mismatch("row " + std::to_string(i) + " differs from the model");
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"push", "push-own", "fill", "fill-own", "append", "append-own", "write", "reset", "copy", "move", "fresh", "reserve", "truncate"};
    return std::string(names[s.kind % kKinds]) + " " + std::to_string(s.a) + " " + std::to_string(s.b);
  }

 private:
  static Row row(std::uint64_t x) { return Row{x, static_cast<std::uint32_t>(x >> 7), static_cast<std::uint32_t>(~x)}; }
  std::uint32_t push(const Row& v) {
    model_.push_back(v);
    return static_cast<std::uint32_t>(model_.size() - 1);
  }
  void fill(memory::Column<Row>& c, std::size_t n, const Row& v) {
    same(c.append(n, v), static_cast<std::uint32_t>(model_.size()));
    model_.insert(model_.end(), n, v);
  }
  static void same(std::uint32_t got, std::uint32_t expected) {
    if (got != expected) throw Mismatch("the first row given back is " + std::to_string(got) + ", the model's " + std::to_string(expected));
  }

  std::unique_ptr<memory::Column<Row>> column_;
  std::vector<Row> model_;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_COLUMNDRIVER_HPP
