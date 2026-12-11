#include "drift/core/delta/Patch.hpp"

#include "drift/core/delta/PlaceText.hpp"
#include "drift/core/delta/Snapshot.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string>
#include <tuple>

#include "drift/core/facts/Containment.hpp"
#include "drift/core/facts/FieldClass.hpp"
#include "drift/core/facts/Frame.hpp"
#include "drift/core/facts/Perspective.hpp"

namespace drift {
namespace core {
namespace delta {

using drift::core::facts::FactBase;
using drift::core::memory::Strings;

using drift::core::facts::FieldClass;
using drift::core::facts::Frame;

Patch Patch::of(const FactBase& before, const FactBase& after, Strings& out_names) {
  if (!before.sealed() || !after.sealed()) throw std::invalid_argument("Patch::of: a version not sealed");
  Patch patch;
  words(before, after, out_names, patch);
  entities(before, after, out_names, patch);
  relations(before, after, out_names, patch);
  findings(before, after, out_names, patch);
  frames(before, after, out_names, patch);
  return patch;
}

void Patch::apply(const FactBase& base, const Strings& names, FactBase& out_next) const {
  Strings held = names;  // the base's texts the patch did not need, added to a copy
  Snapshot version = Snapshot::of(base, held);
  version.advance(*this);
  version.write(held, out_next);
}

bool Patch::empty() const noexcept {
  return !wordsChanged_ && removed_.size() == 0 && key_.size() == 0 && relation_.size() == 0 && finding_.size() == 0 &&
         !frameMoved_;
}

std::size_t Patch::bytes() const noexcept {
  std::size_t total = 0;
  for (const auto* column : {&kindWord_, &relationWord_, &fieldKind_, &fieldWord_, &removed_, &key_, &kind_, &parent_,
                             &movedAt_, &before_, &whole_, &valueEnd_, &valueField_, &valueText_, &relation_, &finding_, &bound_,
                             &frame_})
    total += column->capacityRows() * sizeof(std::uint32_t);
  for (const auto* column : {&kindShape_, &relationDerived_, &fieldClass_}) total += column->capacityRows();
  return total;
}

std::vector<std::pair<std::uint32_t, std::uint32_t>> Patch::writtenValues(std::uint32_t i) const {
  std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
  const std::uint32_t end = valueEnd_[i];
  for (std::uint32_t v = i == 0 ? 0 : valueEnd_[i - 1]; v < end; ++v) out.emplace_back(valueField_[v], valueText_[v]);
  return out;
}

std::uint32_t Patch::writtenOf(std::uint32_t key) const noexcept {
  for (std::uint32_t i = 0; i < key_.size(); ++i)
    if (key_[i] == key) return i;
  return none();
}

std::uint32_t Patch::rankOf(const drift::core::memory::Column<std::uint32_t>& entries, std::uint32_t i) noexcept {
  const std::uint32_t* begin = entries.data();
  const std::uint32_t* end = begin + entries.size();
  const std::uint32_t* at = std::lower_bound(begin, end, i);
  return at != end && *at == i ? static_cast<std::uint32_t>(at - begin) : none();
}

std::uint32_t Patch::writtenKind(std::uint32_t i) const {
  const std::uint32_t row = rankOf(whole_, i);
  return row == none() ? none() : kind_[row];
}

std::uint32_t Patch::writtenParent(std::uint32_t i) const {
  const std::uint32_t row = rankOf(whole_, i);
  return row == none() ? none() : parent_[row];
}

bool Patch::writtenBefore(std::uint32_t i, std::uint32_t& out_key) const noexcept {
  const std::uint32_t row = rankOf(movedAt_, i);
  if (row == none()) return false;
  out_key = before_[row];
  return true;
}

std::vector<std::pair<std::uint32_t, std::uint32_t>> Patch::valuesOf(
    std::uint32_t i, const std::vector<std::pair<std::uint32_t, std::uint32_t>>& earlier) const {
  if (writtenWhole(i)) return writtenValues(i);
  std::vector<std::pair<std::uint32_t, std::uint32_t>> out = earlier;
  for (const auto& [position, text] : writtenValues(i)) {
    if (position >= out.size()) throw std::invalid_argument("Patch::valuesOf: a field past the entity's");
    out[position].second = text;
  }
  return out;
}

bool Patch::isRemoved(std::uint32_t key) const noexcept {
  return std::binary_search(removed_.data(), removed_.data() + removed_.size(), key);
}

// ---- taking a patch ------------------------------------------------------------------------------------------------

void Patch::words(const FactBase& before, const FactBase& after, Strings& out_names, Patch& out_patch) {
  using Word = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>;  // a field's kind or 0, name, shape or class
  const auto wordsOf = [&out_names](const FactBase& facts) {
    std::vector<Word> out;
    for (std::uint32_t k = 0; k < facts.kinds(); ++k)
      out.emplace_back(0, out_names.intern(facts.kindName(k)),
                       static_cast<std::uint32_t>(facts.perspectiveOf(k)) << 4 | static_cast<std::uint32_t>(facts.childrenOf(k)));
    for (std::uint32_t r = 0; r < facts.relationKinds(); ++r)
      out.emplace_back(1, out_names.intern(facts.relationKindName(r)), facts.derived(r) ? 1u : 0u);
    for (std::uint32_t f = 0; f < facts.fields(); ++f)
      out.emplace_back(2 + out_names.intern(facts.kindName(facts.fieldKindOf(f))), out_names.intern(facts.fieldName(f)),
                       static_cast<std::uint32_t>(facts.classOf(f)));
    return out;  // in the order declared: rows follow it
  };
  if (wordsOf(before) == wordsOf(after)) return;
  out_patch.wordsChanged_ = true;
  for (std::uint32_t k = 0; k < after.kinds(); ++k) {
    out_patch.kindWord_.push(out_names.intern(after.kindName(k)));
    out_patch.kindShape_.push(static_cast<std::uint8_t>(static_cast<std::uint32_t>(after.perspectiveOf(k)) << 4 |
                                                        static_cast<std::uint32_t>(after.childrenOf(k))));
  }
  for (std::uint32_t r = 0; r < after.relationKinds(); ++r) {
    out_patch.relationWord_.push(out_names.intern(after.relationKindName(r)));
    out_patch.relationDerived_.push(after.derived(r) ? 1 : 0);
  }
  for (std::uint32_t f = 0; f < after.fields(); ++f) {
    out_patch.fieldKind_.push(out_names.intern(after.kindName(after.fieldKindOf(f))));
    out_patch.fieldWord_.push(out_names.intern(after.fieldName(f)));
    out_patch.fieldClass_.push(static_cast<std::uint8_t>(after.classOf(f)));
  }
}

void Patch::entities(const FactBase& before, const FactBase& after, Strings& out_names, Patch& out_patch) {
  for (std::uint32_t a = 0; a < after.entities(); ++a) {
    const std::uint32_t b = before.entityOf(after.key(a));
    if (b != none() && same(before, b, after, a)) continue;
    out_patch.key_.push(out_names.intern(after.key(a)));
    const bool keptBefore = b != none() && (b == 0) == (a == 0) && (a == 0 || before.key(b - 1) == after.key(a - 1));
    if (!keptBefore) {  // the key before it, held only where it is another than in the earlier version
      out_patch.movedAt_.push(out_patch.key_.size() - 1);
      out_patch.before_.push(a == 0 ? none() : out_names.intern(after.key(a - 1)));
    }
    const auto afterValues = after.values(a);
    bool whole = true;
    if (b != none() && before.kindName(before.kindOf(b)) == after.kindName(after.kindOf(a)) &&
        before.parentKey(b) == after.parentKey(a)) {
      const auto beforeValues = before.values(b);
      whole = beforeValues.size() != afterValues.size();
      for (std::size_t j = 0; !whole && j < afterValues.size(); ++j)
        whole = before.fieldName(beforeValues[j].first) != after.fieldName(afterValues[j].first);
      for (std::size_t j = 0; !whole && j < afterValues.size(); ++j)
        if (beforeValues[j].second != afterValues[j].second) {
          out_patch.valueField_.push(static_cast<std::uint32_t>(j));  // by position: the names are the earlier's
          out_patch.valueText_.push(PlaceText::intern(out_names, afterValues[j].second,
                                                      after.classOf(afterValues[j].first) == FieldClass::Cosmetic));
        }
    }
    if (whole) {
      out_patch.whole_.push(out_patch.key_.size() - 1);
      out_patch.kind_.push(out_names.intern(after.kindName(after.kindOf(a))));
      out_patch.parent_.push(idOf(out_names, after.parentKey(a)));
    }
    for (std::size_t j = 0; whole && j < afterValues.size(); ++j) {
      out_patch.valueField_.push(out_names.intern(after.fieldName(afterValues[j].first)));
      out_patch.valueText_.push(PlaceText::intern(out_names, afterValues[j].second,
                                                  after.classOf(afterValues[j].first) == FieldClass::Cosmetic));
    }
    out_patch.valueEnd_.push(out_patch.valueText_.size());
  }
  std::vector<std::uint32_t> removed;
  for (std::uint32_t b = 0; b < before.entities(); ++b)
    if (after.entityOf(before.key(b)) == none()) removed.push_back(out_names.intern(before.key(b)));
  std::sort(removed.begin(), removed.end());
  for (const std::uint32_t key : removed) out_patch.removed_.push(key);
}

bool Patch::same(const FactBase& before, std::uint32_t b, const FactBase& after, std::uint32_t a) {
  if (before.kindName(before.kindOf(b)) != after.kindName(after.kindOf(a))) return false;
  if (before.parentKey(b) != after.parentKey(a)) return false;
  if ((b == 0) != (a == 0) || (b != 0 && before.key(b - 1) != after.key(a - 1))) return false;  // the key before it
  const auto beforeValues = before.values(b);
  const auto afterValues = after.values(a);
  if (beforeValues.size() != afterValues.size()) return false;
  for (std::size_t i = 0; i < afterValues.size(); ++i)
    if (beforeValues[i].second != afterValues[i].second ||
        before.fieldName(beforeValues[i].first) != after.fieldName(afterValues[i].first))
      return false;
  return true;
}

void Patch::relations(const FactBase& before, const FactBase& after, Strings& out_names, Patch& out_patch) {
  std::vector<Record> gone, come;
  counted(relationRecords(before, out_names), relationRecords(after, out_names), gone, come);
  for (const auto* side : {&gone, &come})
    for (const Record& record : *side) {
      out_patch.relation_.push(side == &gone ? 0 : 1);
      for (const std::uint32_t id : record) out_patch.relation_.push(id);
    }
}

void Patch::findings(const FactBase& before, const FactBase& after, Strings& out_names, Patch& out_patch) {
  std::vector<Record> gone, come;
  counted(findingRecords(before, out_names), findingRecords(after, out_names), gone, come);
  for (const auto* side : {&gone, &come})
    for (const Record& record : *side) {
      out_patch.finding_.push(side == &gone ? 0 : 1);
      for (std::size_t i = 0; i < 5; ++i) out_patch.finding_.push(record[i]);  // code, severity, subject, message, place
      out_patch.finding_.push(static_cast<std::uint32_t>(record.size() - 5));
      for (std::size_t i = 5; i < record.size(); ++i) out_patch.bound_.push(record[i]);
    }
}

void Patch::frames(const FactBase& before, const FactBase& after, Strings& out_names, Patch& out_patch) {
  const Frame& was = before.frame();
  const Frame& is = after.frame();
  out_patch.frameMoved_ = was.tool != is.tool || was.engine != is.engine || was.roots != is.roots;
  out_patch.frameChanged_ = out_patch.frameMoved_ || was.revision != is.revision;
  if (!out_patch.frameChanged_) return;
  for (const std::string* text : {&is.tool, &is.engine, &is.revision}) out_patch.frame_.push(idOf(out_names, *text));
  for (const std::string& root : is.roots) out_patch.frame_.push(out_names.intern(root));
}

std::uint32_t Patch::idOf(Strings& out_names, std::string_view text) {
  return text.empty() ? none() : out_names.intern(text);
}

std::vector<Patch::Record> Patch::relationRecords(const FactBase& facts, Strings& out_names) {
  std::vector<Record> out;
  out.reserve(facts.relations());
  for (std::uint32_t r = 0; r < facts.relations(); ++r)
    out.push_back({out_names.intern(facts.relationKindName(facts.relationKindOf(r))), out_names.intern(facts.from(r)),
                   out_names.intern(facts.to(r)), idOf(out_names, facts.qualifier(r))});
  return out;
}

std::vector<Patch::Record> Patch::findingRecords(const FactBase& facts, Strings& out_names) {
  std::vector<Record> out;
  out.reserve(facts.findings());
  for (std::uint32_t f = 0; f < facts.findings(); ++f) {
    Record record{idOf(out_names, facts.code(f)), idOf(out_names, facts.severity(f)), idOf(out_names, facts.subject(f)),
                  idOf(out_names, facts.message(f)), facts.place(f).empty() ? none() : PlaceText::intern(out_names, facts.place(f), true)};
    for (const std::string_view key : facts.boundKeys(f)) record.push_back(out_names.intern(key));
    out.push_back(std::move(record));
  }
  return out;
}

void Patch::counted(std::vector<Record> before, std::vector<Record> after, std::vector<Record>& out_gone,
                    std::vector<Record>& out_come) {
  std::sort(before.begin(), before.end());
  std::sort(after.begin(), after.end());
  std::set_difference(before.begin(), before.end(), after.begin(), after.end(), std::back_inserter(out_gone));
  std::set_difference(after.begin(), after.end(), before.begin(), before.end(), std::back_inserter(out_come));
}

}  // namespace delta
}  // namespace core
}  // namespace drift
