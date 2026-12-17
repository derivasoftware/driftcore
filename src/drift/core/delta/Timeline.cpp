#include "drift/core/delta/Timeline.hpp"

#include <algorithm>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/PlaceText.hpp"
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

Timeline::Timeline(const Ladder& ladder) : ladder_(&ladder) {}

bool Timeline::append(std::string revision, FactBase next) {
  std::optional<Correspondence> unread;
  return append(std::move(revision), std::move(next), unread);
}

bool Timeline::append(std::string revision, FactBase next, std::optional<Correspondence>& out_pairs) {
  return step(std::move(revision), nullptr, next, nullptr, out_pairs);
}

bool Timeline::append(std::string revision, const LadderSide* last, const LadderSide& next,
                      std::optional<Correspondence>& out_pairs) {
  if (ladder_ == nullptr) throw std::invalid_argument("Timeline::append: sides handed to a timeline with no ladder");
  if (last == nullptr && !steps_.empty()) throw std::invalid_argument("Timeline::append: no side for the last version");
  return step(std::move(revision), last, next.facts(), &next, out_pairs);
}

bool Timeline::step(std::string revision, const LadderSide* lastSide, const FactBase& next, const LadderSide* nextSide,
                    std::optional<Correspondence>& out_pairs) {
  out_pairs.reset();
  if (!next.sealed()) throw std::invalid_argument("Timeline::append: a version not sealed");
  // the last version: the caller's, held since it handed it in (DS-1280); else written out from the ids only while the
  // next patch is taken
  FactBase written;
  if (lastSide == nullptr) tip_.write(names_, written);
  const FactBase& last = lastSide != nullptr ? lastSide->facts() : written;
  Patch patch = Patch::of(last, next, names_);
  if (!steps_.empty() && patch.empty()) {
    revisions_.back().push_back(std::move(revision));
    return false;
  }
  tip_.advance(patch);
  if (ladder_ != nullptr && !steps_.empty()) {
    out_pairs.emplace(lastSide != nullptr && nextSide != nullptr ? ladder_->matchSides(*lastSide, *nextSide) : ladder_->match(last, next));
    keepPairs(*out_pairs);
  }
  pairEnd_.push_back(static_cast<std::uint32_t>(pairFrom_.size()));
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
  std::uint32_t id = names_.find(key);
  if (id == none()) return out;
  for (std::uint32_t step = steps(); step-- > 0;)  // back to the first key the ladder paired it from
    if (const std::uint32_t row = pairTo(step, id); row != none()) id = pairFrom_[row];
  std::vector<FieldWord> words;  // the fields declared at each step, to tell a cosmetic one
  bool present = false;
  std::uint32_t kind = none(), parent = none();
  Values values;
  for (std::uint32_t step = 0; step < steps(); ++step) {
    const Patch& patch = steps_[step];
    const std::string& revision = revisions_[step].front();
    if (patch.wordsChanged()) {
      words.clear();
      for (std::uint32_t f = 0; f < patch.fieldWords(); ++f)
        words.emplace_back(patch.fieldWordKind(f), patch.fieldWord(f), patch.fieldWordClass(f));
      std::sort(words.begin(), words.end());
    }
    if (const std::uint32_t row = present ? pairFrom(step, id) : none(); row != none()) {
      const std::uint32_t to = pairTo_[row];
      const std::uint32_t i = patch.writtenOf(to);
      HistoryEvent event{step, revision, Happened::Matched, {}, std::string(names_.view(to)),
                         std::string(Pair::nameOf(pairRule_[row])), pairProposed_[row] != 0};
      if (i != none()) {  // the later key is written here: what changed across the pair
        bool moved = false;
        const Values written = patch.valuesOf(i, values);
        const bool whole = patch.writtenWhole(i);
        event.fields = changed(words, kind, parent, values, whole ? patch.writtenKind(i) : kind,
                               whole ? patch.writtenParent(i) : parent, written, moved);
        if (whole) {
          kind = patch.writtenKind(i);
          parent = patch.writtenParent(i);
        }
        values = written;
      }
      out.events.push_back(std::move(event));
      id = to;
      continue;
    }
    const std::string at(names_.view(id));
    if (present && patch.isRemoved(id)) {
      out.events.push_back({step, revision, Happened::Removed, {}, at});
      present = false;
      continue;
    }
    const std::uint32_t i = patch.writtenOf(id);
    if (i == none()) continue;
    const Values written = patch.valuesOf(i, values);
    if (!present) {
      out.events.push_back({step, revision, Happened::Added, {}, at});
    } else {
      bool moved = false;
      const bool whole = patch.writtenWhole(i);
      std::vector<std::string> fields = changed(words, kind, parent, values, whole ? patch.writtenKind(i) : kind,
                                                whole ? patch.writtenParent(i) : parent, written, moved);
      if (!fields.empty())
        out.events.push_back({step, revision, Happened::Changed, std::move(fields), at});
      else if (moved)
        out.events.push_back({step, revision, Happened::Moved, {}, at});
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

Lives Timeline::lives(const std::vector<std::string>& boxKinds) const {
  struct Entity {
    std::uint32_t kind;
    std::uint32_t parent;
    Values values;
  };
  std::unordered_set<std::uint32_t> isBoxKind;
  for (const std::string& name : boxKinds)
    if (const std::uint32_t id = names_.find(name); id != none()) isBoxKind.insert(id);
  Lives out;
  std::vector<std::uint32_t> keyOf, kindOf, parentKey;              // a box's last key, kind and parent's key, as ids
  std::vector<std::vector<std::pair<std::uint32_t, std::uint32_t>>> life;
  std::vector<std::vector<std::pair<std::uint32_t, std::uint32_t>>> renamed;  // per box: (step, the key before), as ids
  std::vector<std::uint8_t> open;                                    // its last span runs on
  std::unordered_map<std::uint32_t, std::uint32_t> boxOf;           // a key, as an id, to its box, for good
  std::unordered_map<std::uint32_t, Entity> alive;                  // the version at the step walked
  std::unordered_map<std::uint32_t, std::uint32_t> members;         // a key's live members that are not boxes
  std::vector<FieldWord> words;
  std::map<std::uint32_t, Happened> touched;                         // the step's boxes, ascending
  const auto touch = [&](std::uint32_t box, Happened happened) {
    const auto at = touched.find(box);
    if (at == touched.end())
      touched.emplace(box, happened);
    else if (Lives::strength(happened) > Lives::strength(at->second))
      at->second = happened;
  };
  const auto boxAt = [&](std::uint32_t key) {  // the box a key is, or none()
    const auto at = boxOf.find(key);
    return at == boxOf.end() ? none() : at->second;
  };
  const auto openBox = [&](std::uint32_t box, std::uint32_t step) {
    if (!open[box]) life[box].emplace_back(step, none());
    open[box] = 1;
  };
  for (std::uint32_t step = 0; step < steps(); ++step) {
    const Patch& patch = steps_[step];
    touched.clear();
    if (patch.wordsChanged()) {
      words.clear();
      for (std::uint32_t f = 0; f < patch.fieldWords(); ++f)
        words.emplace_back(patch.fieldWordKind(f), patch.fieldWord(f), patch.fieldWordClass(f));
      std::sort(words.begin(), words.end());
    }
    // the ladder's pairs first: a later key goes on as its earlier key's box
    std::unordered_set<std::uint32_t> pairedFrom, pairedTo;
    for (std::uint32_t row = step == 0 ? 0 : pairEnd_[step - 1]; row < pairEnd_[step]; ++row) {
      const std::uint32_t from = pairFrom_[row], to = pairTo_[row];
      pairedFrom.insert(from);
      pairedTo.insert(to);
      if (const std::uint32_t box = boxAt(from); box != none()) {
        boxOf[to] = box;
        if (keyOf[box] != to) renamed[box].emplace_back(step, keyOf[box]);
        keyOf[box] = to;
        touch(box, Happened::Matched);
      }
    }
    for (std::uint32_t r = 0; r < patch.removedKeys(); ++r) {
      const std::uint32_t key = patch.removedKey(r);
      const auto gone = alive.find(key);
      if (gone == alive.end()) continue;
      const std::uint32_t box = isBoxKind.count(gone->second.kind) != 0 ? boxAt(key) : none();
      if (box != none()) {
        if (pairedFrom.count(key) == 0 && keyOf[box] == key) {
          life[box].back().second = step;
          open[box] = 0;
          touch(box, Happened::Removed);
        }
      } else {
        if (members[gone->second.parent] > 0) --members[gone->second.parent];
        if (const std::uint32_t home = boxAt(gone->second.parent); home != none()) touch(home, Happened::Changed);
      }
      alive.erase(gone);
    }
    for (std::uint32_t i = 0; i < patch.written(); ++i) {
      const std::uint32_t key = patch.writtenKey(i);
      const bool whole = patch.writtenWhole(i);
      const auto was = alive.find(key);
      if (was == alive.end()) {  // a key the version before did not hold
        Entity entity{patch.writtenKind(i), patch.writtenParent(i), patch.valuesOf(i, {})};
        if (isBoxKind.count(entity.kind) != 0) {
          std::uint32_t box = boxAt(key);
          if (box == none()) {
            box = static_cast<std::uint32_t>(keyOf.size());
            boxOf[key] = box;
            keyOf.push_back(key);
            kindOf.push_back(entity.kind);
            parentKey.push_back(none());
            life.emplace_back();
            renamed.emplace_back();
            open.push_back(0);
          }
          keyOf[box] = key;
          kindOf[box] = entity.kind;
          parentKey[box] = entity.parent;
          const bool goesOn = pairedTo.count(key) != 0 && open[box];
          openBox(box, step);
          if (!goesOn) touch(box, Happened::Added);
        } else {
          ++members[entity.parent];
          if (const std::uint32_t home = boxAt(entity.parent); home != none()) touch(home, Happened::Changed);
        }
        alive.emplace(key, std::move(entity));
        continue;
      }
      Entity& entity = was->second;
      const std::uint32_t kind = whole ? patch.writtenKind(i) : entity.kind;
      const std::uint32_t parent = whole ? patch.writtenParent(i) : entity.parent;
      Values written = patch.valuesOf(i, entity.values);
      bool moved = false;
      const bool changed =
          !this->changed(words, entity.kind, entity.parent, entity.values, kind, parent, written, moved).empty();
      const bool isBox = isBoxKind.count(entity.kind) != 0;
      const std::uint32_t box = isBox ? boxAt(key) : boxAt(parent);
      if (!isBox && parent != entity.parent) {  // a member moving between boxes touches the one it left too
        if (members[entity.parent] > 0) --members[entity.parent];
        ++members[parent];
        if (const std::uint32_t left = boxAt(entity.parent); left != none()) touch(left, Happened::Changed);
      }
      if (box != none() && (changed || moved)) touch(box, changed ? Happened::Changed : Happened::Moved);
      if (isBox && box != none()) {
        kindOf[box] = kind;
        parentKey[box] = parent;
      }
      entity = Entity{kind, parent, std::move(written)};
    }
    for (std::uint32_t box = 0; box < keyOf.size(); ++box)
      if (open[box]) {
        const auto held = members.find(keyOf[box]);
        const std::uint32_t weight = (held == members.end() ? 0 : held->second) + 1;
        if (box >= out.weight_.size()) out.weight_.resize(box + 1, 1);
        out.weight_[box] = std::max(out.weight_[box], weight);
      }
    for (const auto& t : touched) {
      out.touchBox_.push_back(t.first);
      out.touchHow_.push_back(t.second);
    }
    out.touchEnd_.push_back(static_cast<std::uint32_t>(out.touchBox_.size()));
    out.revision_.push_back(revisions_[step].front());
  }
  out.weight_.resize(keyOf.size(), 1);
  for (std::uint32_t box = 0; box < keyOf.size(); ++box) {
    out.key_.emplace_back(names_.view(keyOf[box]));
    out.kind_.emplace_back(names_.view(kindOf[box]));
    const std::uint32_t home = parentKey[box] == none() ? none() : boxAt(parentKey[box]);
    out.parent_.push_back(home == box ? Lives::none() : (home == none() ? Lives::none() : home));
    for (auto span : life[box]) {
      out.spanFrom_.push_back(span.first);
      out.spanTo_.push_back(span.second == none() ? steps() : span.second);
    }
    out.spanEnd_.push_back(static_cast<std::uint32_t>(out.spanFrom_.size()));
    for (const auto& rename : renamed[box]) {
      out.wasStep_.push_back(rename.first);
      out.wasKey_.emplace_back(names_.view(rename.second));
    }
    out.wasEnd_.push_back(static_cast<std::uint32_t>(out.wasStep_.size()));
  }
  return out;
}

void Timeline::keepPairs(const Correspondence& correspondence) {
  for (const Pair& pair : correspondence.pairs()) {
    if (pair.before == pair.after) continue;
    pairFrom_.push_back(names_.intern(pair.before));
    pairTo_.push_back(names_.intern(pair.after));
    pairRule_.push_back(pair.rule);
    pairProposed_.push_back(pair.proposed ? 1 : 0);
  }
}

std::uint32_t Timeline::pairFrom(std::uint32_t step, std::uint32_t key) const noexcept {
  for (std::uint32_t row = step == 0 ? 0 : pairEnd_[step - 1]; row < pairEnd_[step]; ++row)
    if (pairFrom_[row] == key) return row;
  return none();
}

std::uint32_t Timeline::pairTo(std::uint32_t step, std::uint32_t key) const noexcept {
  for (std::uint32_t row = step == 0 ? 0 : pairEnd_[step - 1]; row < pairEnd_[step]; ++row)
    if (pairTo_[row] == key) return row;
  return none();
}

std::size_t Timeline::bytes() const noexcept {
  std::size_t total = names_.blobBytes() + std::size_t{names_.size()} * 2 * sizeof(std::uint32_t) +
                      names_.slotCount() * sizeof(std::uint32_t);
  for (const Patch& patch : steps_) total += sizeof(Patch) + patch.bytes();
  total += tip_.bytes();
  total += (pairEnd_.capacity() + pairFrom_.capacity() + pairTo_.capacity()) * sizeof(std::uint32_t) +
           pairRule_.capacity() * sizeof(Rule) + pairProposed_.capacity();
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
    if (restated(words, kind, field)) return;  // another field told again: that field tells the change (DS-1206)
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
      if (was[b].second != is[a].second &&  // a place that only shifts line or column is where it was (DS-1157)
          !(cosmetic(words, kindAfter, is[a].first) && PlaceText::sameFile(names_, was[b].second, is[a].second)))
        note(kindAfter, is[a].first);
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

bool Timeline::restated(const std::vector<FieldWord>& words, std::uint32_t kind, std::uint32_t field) {
  const auto at = std::lower_bound(words.begin(), words.end(), FieldWord{kind, field, FieldClass::Semantic});
  return at != words.end() && std::get<0>(*at) == kind && std::get<1>(*at) == field &&
         std::get<2>(*at) == FieldClass::Restated;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
