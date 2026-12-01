#ifndef DRIFT_CORE_TEST_STRINGSDRIVER_HPP
#define DRIFT_CORE_TEST_STRINGSDRIVER_HPP

// Strings against a std::unordered_map plus a std::vector (MEMORY-TEST-CATALOGUE.md section 8, the Strings row).
// Operations: intern (a new text, an existing one, a part of a view of its own: AL9, read before the blob moves; the
// empty text, embedded NULs, UTF-8, shared prefixes), find (present, absent), view, reset, absorb (another table, and
// itself), move, a fresh small table. After every step: ids in arrival order, the size, a sampled view, and the
// table under three quarters full.

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../Property.hpp"
#include "Failures.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace test {

class StringsDriver {
 public:
  static constexpr const char* name = "Strings";
  static void failAt(std::size_t nth) { failBlockAt(nth); }
  using NameId = std::uint32_t;
  enum Kind : std::uint8_t { kInternNew, kInternKnown, kInternOwn, kFind, kReset, kAbsorb, kAbsorbSelf, kMove, kFresh, kCopy, kKinds };

  StringsDriver() : strings_(std::make_unique<memory::Strings>(1, 16)) {}  // small: the blob and table grow early

  Step draw(Rng& rng) {
    static const Kind weights[] = {kInternNew, kInternNew, kInternNew, kInternNew, kInternKnown, kInternKnown,
                                   kInternOwn, kInternOwn, kFind, kFind, kFind, kAbsorb, kAbsorbSelf, kMove, kCopy};
    if (rng() % 256 == 0) return Step{kReset, rng(), rng(), rng()};
    if (rng() % 128 == 0) return Step{kFresh, rng(), rng(), rng()};
    return Step{static_cast<std::uint8_t>(weights[rng() % (sizeof weights / sizeof weights[0])]), rng(), rng(), rng()};
  }

  void apply(const Step& s) {
    memory::Strings& t = *strings_;
    switch (s.kind % kKinds) {
      case kInternNew: intern(t, text(s.a, s.b)); break;
      case kInternKnown:
        if (!texts_.empty()) intern(t, texts_[s.a % texts_.size()]);
        break;
      case kInternOwn: {
        // a part of a view into its own blob, passed as it is: the table reads it before the blob can move
        if (texts_.empty()) break;
        const NameId id = static_cast<NameId>(s.a % texts_.size());
        const std::string_view whole = t.view(id);
        const std::size_t from = whole.empty() ? 0 : s.b % whole.size();
        const std::size_t n = whole.size() - from == 0 ? 0 : s.c % (whole.size() - from + 1);
        const std::string expected(whole.substr(from, n));
        const NameId got = t.intern(whole.substr(from, n));
        model(expected, got);
        break;
      }
      case kFind: {
        const std::string probe = s.c % 2 == 0 && !texts_.empty() ? texts_[s.a % texts_.size()] : text(s.a, s.b);
        const auto it = ids_.find(probe);
        const NameId expected = it == ids_.end() ? memory::Strings::none() : it->second;
        if (t.find(probe) != expected) throw Mismatch("find disagrees with the model");
        break;
      }
      case kReset:
        t.reset();
        ids_.clear();
        texts_.clear();
        break;
      case kAbsorb: {
        memory::Strings other(1, 16);
        std::vector<std::string> theirs;
        for (std::uint64_t i = 0, n = s.b % 24; i < n; ++i) {
          // half known here, half new: the map must send each to the right id
          theirs.push_back(i % 2 == 0 && !texts_.empty() ? texts_[(s.a + i) % texts_.size()] : text(s.a + i, s.c));
          other.intern(theirs.back());
        }
        const auto map = t.absorb(other);
        for (NameId i = 0; i < other.size(); ++i) {
          const std::string theirText(other.view(i));
          const NameId expected = remember(theirText);
          if (map[i] != expected) throw Mismatch("absorb sent another table's id " + std::to_string(i) + " to the wrong id");
        }
        break;
      }
      case kAbsorbSelf: {
        const auto map = t.absorb(t);
        if (map.size() != texts_.size()) throw Mismatch("absorbing itself gave a map of another size");
        for (NameId i = 0; i < map.size(); ++i)
          if (map[i] != i) throw Mismatch("absorbing itself did not map every id to itself");
        break;
      }
      case kMove: {
        std::unique_ptr<memory::Strings> source = std::move(strings_);
        strings_ = std::make_unique<memory::Strings>(std::move(*source));
        // the moved-from table is empty and usable: it interns from id 0 (the design's rule for every type)
        if (source->size() != 0) throw Mismatch("a moved-from table still holds names");
        if (source->intern("probe") != 0) throw Mismatch("a moved-from table does not intern from id 0");
        break;
      }
      case kFresh:
        strings_ = std::make_unique<memory::Strings>(1 + s.a % 4, 1 + s.b % 32);
        ids_.clear();
        texts_.clear();
        break;
      case kCopy: {
        // a copy holds the same names and is an interner of its own: what it interns the source does not hold
        memory::Strings copy = t;
        const std::string extra = "\x01copy-only-" + std::to_string(s.a);
        if (copy.size() != t.size()) throw Mismatch("a copy holds another number of names");
        for (NameId id = 0; id < t.size(); id += 1 + static_cast<NameId>(s.b % 7))
          if (copy.view(id) != t.view(id)) throw Mismatch("a copy's text differs from the source's");
        if (t.find(extra) == memory::Strings::none()) {
          copy.intern(extra);
          if (t.find(extra) != memory::Strings::none()) throw Mismatch("interning into a copy changed the source");
        }
        break;
      }
    }
    invariants();
    if (!texts_.empty()) check(static_cast<NameId>(s.c % texts_.size()));
  }

  void verify() {
    invariants();
    for (NameId i = 0; i < texts_.size(); ++i) check(i);
    for (const auto& [text, id] : ids_)
      if (strings_->find(text) != id) throw Mismatch("find of a known text gave another id");
  }

  static std::string describe(const Step& s) {
    static const char* names[] = {"intern-new", "intern-known", "intern-own", "find", "reset", "absorb", "absorb-self", "move", "fresh", "copy"};
    return std::string(names[s.kind % kKinds]) + " " + std::to_string(s.a) + " " + std::to_string(s.b);
  }

 private:
  /// A text drawn from a small alphabet (so texts repeat and share prefixes), with the empty text, embedded NULs and
  /// multi-byte UTF-8 among them.
  static std::string text(std::uint64_t a, std::uint64_t b) {
    static const char* pieces[] = {"a", "b", "ab", "::", "@", "pkg", "Class", "\xC3\xB1", "\xE2\x82\xAC", ""};  // 9: a NUL, pushed below
    std::string out;
    for (std::uint64_t i = 0, n = a % 7; i < n; ++i) {
      const std::uint64_t k = (b >> (4 * i)) % 10;
      if (k == 9) out.push_back('\0');
      else out += pieces[k];
    }
    return out;
  }

  NameId remember(const std::string& t) {
    const auto it = ids_.find(t);
    if (it != ids_.end()) return it->second;
    const NameId id = static_cast<NameId>(texts_.size());
    ids_.emplace(t, id);
    texts_.push_back(t);
    return id;
  }

  void model(const std::string& t, NameId got) {
    const NameId expected = remember(t);
    if (got != expected)
      throw Mismatch("intern gave id " + std::to_string(got) + ", the model's arrival order " + std::to_string(expected));
  }

  void intern(memory::Strings& table, const std::string& t) { model(t, table.intern(t)); }

  void invariants() const {
    const memory::Strings& t = *strings_;
    if (t.size() != texts_.size()) throw Mismatch("size " + std::to_string(t.size()) + ", the model " + std::to_string(texts_.size()));
    if (std::uint64_t{t.size()} * 4 >= std::uint64_t{t.slotCount()} * 3) throw Mismatch("the table is three quarters full or more");
  }

  void check(NameId id) const {
    if (strings_->view(id) != texts_[id]) throw Mismatch("the view of id " + std::to_string(id) + " differs from its text");
  }

  std::unique_ptr<memory::Strings> strings_;
  std::unordered_map<std::string, NameId> ids_;
  std::vector<std::string> texts_;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_STRINGSDRIVER_HPP
