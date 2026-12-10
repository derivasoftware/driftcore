#include "drift/core/delta/Timeline.hpp"

#include <algorithm>
#include <stdexcept>

#include "drift/core/delta/Print.hpp"
#include "drift/core/delta/Snapshot.hpp"
#include "drift/core/facts/FieldClass.hpp"

namespace drift {
namespace core {
namespace delta {

using drift::core::facts::FactBase;
using drift::core::memory::Strings;

using drift::core::facts::FieldClass;

Timeline::Timeline() = default;

bool Timeline::append(std::string revision, FactBase next) {
  if (!next.sealed()) throw std::invalid_argument("Timeline::append: a version not sealed");
  FactBase last;  // the last version written out only while the next patch is taken
  tip_.write(names_, last);
  Patch patch = Patch::of(last, next, names_);
  if (!steps_.empty() && patch.empty()) {
    revisions_.back().push_back(std::move(revision));
    return false;
  }
  tip_.advance(patch);
  steps_.push_back(patch.fitted());
  revisions_.push_back({std::move(revision)});
  return true;
}

const std::vector<std::string>& Timeline::revisions(std::uint32_t step) const {
  if (step >= steps()) throw std::invalid_argument("Timeline::revisions: a step past the last");
  return revisions_[step];
}

std::uint32_t Timeline::stepOf(std::string_view revision) const noexcept {
  for (std::uint32_t step = 0; step < steps(); ++step)
    for (const std::string& name : revisions_[step])
      if (name == revision) return step;
  return none();
}

FactBase Timeline::at(std::uint32_t step) const {
  if (step >= steps()) throw std::invalid_argument("Timeline::at: a step past the last");
  Snapshot version;
  for (std::uint32_t s = 0; s <= step; ++s) version.advance(steps_[s]);
  FactBase out;
  version.write(names_, out);
  return out;
}

Between Timeline::between(std::uint32_t earlier, std::uint32_t later) const {
  if (earlier >= steps() || later >= steps()) throw std::invalid_argument("Timeline::between: a step past the last");
  // one replay: the first of the two written on the way to the second
  const std::uint32_t first = std::min(earlier, later), last = std::max(earlier, later);
  Snapshot version;
  FactBase atFirst, atLast;
  for (std::uint32_t s = 0; s <= last; ++s) {
    version.advance(steps_[s]);
    if (s == first) version.write(names_, atFirst);
  }
  version.write(names_, atLast);
  const Print printFirst(atFirst), printLast(atLast);
  return Between{earlier <= later ? Print::diff(printFirst, printLast) : Print::diff(printLast, printFirst), true};
}

History Timeline::history(std::string_view key) const {
  History out{std::string(key), true, {}};
  const std::uint32_t id = names_.find(key);
  if (id == none()) return out;
  std::vector<FieldWord> words;  // the fields declared at each step, to tell a cosmetic one
  bool present = false;
  std::uint32_t kind = none(), parent = none();
  Values values;
  for (std::uint32_t step = 0; step < steps(); ++step) {
    const Patch& patch = steps_[step];
    if (patch.wordsChanged()) {
      words.clear();
      for (std::uint32_t f = 0; f < patch.fieldWords(); ++f)
        words.emplace_back(patch.fieldWordKind(f), patch.fieldWord(f), patch.fieldWordClass(f));
      std::sort(words.begin(), words.end());
    }
    if (present && patch.isRemoved(id)) {
      out.events.push_back({step, revisions_[step].front(), Happened::Removed, {}});
      present = false;
      continue;
    }
    const std::uint32_t i = patch.writtenOf(id);
    if (i == none()) continue;
    const Values written = patch.valuesOf(i, values);
    if (!present) {
      out.events.push_back({step, revisions_[step].front(), Happened::Added, {}});
    } else {
      bool moved = false;
      const bool whole = patch.writtenWhole(i);
      std::vector<std::string> fields = changed(words, kind, parent, values, whole ? patch.writtenKind(i) : kind,
                                                whole ? patch.writtenParent(i) : parent, written, moved);
      if (!fields.empty())
        out.events.push_back({step, revisions_[step].front(), Happened::Changed, std::move(fields)});
      else if (moved)
        out.events.push_back({step, revisions_[step].front(), Happened::Moved, {}});
    }
    present = true;
    if (patch.writtenWhole(i)) {
      kind = patch.writtenKind(i);
      parent = patch.writtenParent(i);
    }
    values = written;
  }
  return out;
}

std::size_t Timeline::bytes() const noexcept {
  std::size_t total = names_.blobBytes() + std::size_t{names_.size()} * 2 * sizeof(std::uint32_t) +
                      names_.slotCount() * sizeof(std::uint32_t);
  for (const Patch& patch : steps_) total += sizeof(Patch) + patch.bytes();
  total += tip_.bytes();
  for (const auto& names : revisions_)
    for (const std::string& name : names) total += sizeof(std::string) + name.capacity();
  return total;
}

std::vector<std::string> Timeline::changed(const std::vector<FieldWord>& words, std::uint32_t kindBefore,
                                           std::uint32_t parentBefore, const Values& before, std::uint32_t kindAfter,
                                           std::uint32_t parentAfter, const Values& after, bool& out_moved) const {
  std::vector<std::string> out;
  if (kindBefore != kindAfter) out.emplace_back("kind");
  if (parentBefore != parentAfter) out.emplace_back("parent");
  Values was = before, is = after;
  std::sort(was.begin(), was.end());
  std::sort(is.begin(), is.end());
  std::size_t b = 0, a = 0;
  const auto note = [&](std::uint32_t kind, std::uint32_t field) {
    if (cosmetic(words, kind, field))
      out_moved = true;
    else
      out.emplace_back(names_.view(field));
  };
  while (b < was.size() || a < is.size()) {
    if (a == is.size() || (b < was.size() && was[b].first < is[a].first)) {
      note(kindBefore, was[b++].first);  // went
    } else if (b == was.size() || is[a].first < was[b].first) {
      note(kindAfter, is[a++].first);  // appeared
    } else {
      if (was[b].second != is[a].second) note(kindAfter, is[a].first);
      ++b;
      ++a;
    }
  }
  std::sort(out.begin(), out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

bool Timeline::cosmetic(const std::vector<FieldWord>& words, std::uint32_t kind, std::uint32_t field) {
  const auto at = std::lower_bound(words.begin(), words.end(), FieldWord{kind, field, FieldClass::Semantic});
  return at != words.end() && std::get<0>(*at) == kind && std::get<1>(*at) == field &&
         std::get<2>(*at) == FieldClass::Cosmetic;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
