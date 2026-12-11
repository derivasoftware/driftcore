#include "drift/core/delta/Snapshot.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "drift/core/delta/Patch.hpp"
#include "drift/core/delta/PlaceText.hpp"
#include "drift/core/facts/Containment.hpp"
#include "drift/core/facts/FieldClass.hpp"
#include "drift/core/facts/Frame.hpp"
#include "drift/core/facts/Perspective.hpp"

namespace drift {
namespace core {
namespace delta {

using drift::core::facts::FactBase;
using drift::core::memory::Strings;

using drift::core::facts::Containment;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;

namespace {
constexpr std::uint32_t kNone = drift::core::memory::Strings::none();
constexpr std::uint32_t kWritten = 0x80000000u;  // an entry of the patch, not a row of the version
}  // namespace

Snapshot Snapshot::of(const FactBase& facts, Strings& out_names) {
  if (!facts.sealed()) throw std::invalid_argument("Snapshot::of: a version not sealed");
  Snapshot out;
  for (std::uint32_t k = 0; k < facts.kinds(); ++k) {
    out.kindWord_.push_back(idOf(out_names, facts.kindName(k), false));
    out.kindShape_.push_back(static_cast<std::uint8_t>(static_cast<std::uint32_t>(facts.perspectiveOf(k)) << 4 |
                                                       static_cast<std::uint32_t>(facts.childrenOf(k))));
  }
  for (std::uint32_t r = 0; r < facts.relationKinds(); ++r) {
    out.relationWord_.push_back(idOf(out_names, facts.relationKindName(r), false));
    out.relationDerived_.push_back(facts.derived(r) ? 1 : 0);
  }
  for (std::uint32_t f = 0; f < facts.fields(); ++f) {
    out.fieldKind_.push_back(idOf(out_names, facts.kindName(facts.fieldKindOf(f)), false));
    out.fieldWord_.push_back(idOf(out_names, facts.fieldName(f), false));
    out.fieldClass_.push_back(static_cast<std::uint8_t>(facts.classOf(f)));
  }
  for (std::uint32_t e = 0; e < facts.entities(); ++e) {
    out.key_.push_back(idOf(out_names, facts.key(e), false));
    out.kind_.push_back(idOf(out_names, facts.kindName(facts.kindOf(e)), false));
    out.parent_.push_back(idOf(out_names, facts.parentKey(e), true));
    for (const auto& [field, text] : facts.values(e)) {
      out.valueField_.push_back(idOf(out_names, facts.fieldName(field), false));
      out.valueText_.push_back(PlaceText::intern(out_names, text, facts.classOf(field) == FieldClass::Cosmetic));
    }
    out.valueEnd_.push_back(static_cast<std::uint32_t>(out.valueText_.size()));
  }
  for (std::uint32_t r = 0; r < facts.relations(); ++r)
    out.relation_.push_back({idOf(out_names, facts.relationKindName(facts.relationKindOf(r)), false),
                             idOf(out_names, facts.from(r), false), idOf(out_names, facts.to(r), false),
                             idOf(out_names, facts.qualifier(r), true)});
  for (std::uint32_t f = 0; f < facts.findings(); ++f) {
    Finding finding{idOf(out_names, facts.code(f), true), idOf(out_names, facts.severity(f), true),
                    idOf(out_names, facts.subject(f), true), idOf(out_names, facts.message(f), true),
                    facts.place(f).empty() ? kNone : PlaceText::intern(out_names, facts.place(f), true)};
    for (const std::string_view key : facts.boundKeys(f)) finding.push_back(idOf(out_names, key, false));
    out.finding_.push_back(std::move(finding));
  }
  const Frame& frame = facts.frame();
  for (const std::string* text : {&frame.tool, &frame.engine, &frame.revision}) out.frame_.push_back(idOf(out_names, *text, true));
  for (const std::string& root : frame.roots) out.frame_.push_back(idOf(out_names, root, false));
  return out;
}

void Snapshot::advance(const Patch& patch) {
  if (patch.wordsChanged_) {
    kindWord_.assign(patch.kindWord_.data(), patch.kindWord_.data() + patch.kindWord_.size());
    kindShape_.assign(patch.kindShape_.data(), patch.kindShape_.data() + patch.kindShape_.size());
    relationWord_.assign(patch.relationWord_.data(), patch.relationWord_.data() + patch.relationWord_.size());
    relationDerived_.assign(patch.relationDerived_.data(), patch.relationDerived_.data() + patch.relationDerived_.size());
    fieldKind_.assign(patch.fieldKind_.data(), patch.fieldKind_.data() + patch.fieldKind_.size());
    fieldWord_.assign(patch.fieldWord_.data(), patch.fieldWord_.data() + patch.fieldWord_.size());
    fieldClass_.assign(patch.fieldClass_.data(), patch.fieldClass_.data() + patch.fieldClass_.size());
  }
  advanceEntities(patch);
  advanceRelations(patch);
  advanceFindings(patch);
  if (patch.frameChanged_) frame_.assign(patch.frame_.data(), patch.frame_.data() + patch.frame_.size());
}

void Snapshot::advanceEntities(const Patch& patch) {
  // every key either side names, to index dense tables by
  std::uint32_t bound = 0;
  for (const std::uint32_t key : key_) bound = std::max(bound, key + 1);
  for (std::uint32_t i = 0; i < patch.key_.size(); ++i) bound = std::max(bound, patch.key_[i] + 1);
  for (std::uint32_t i = 0; i < patch.before_.size(); ++i)
    if (patch.before_[i] != kNone) bound = std::max(bound, patch.before_[i] + 1);
  for (std::uint32_t i = 0; i < patch.removed_.size(); ++i) bound = std::max(bound, patch.removed_[i] + 1);
  std::vector<std::uint8_t> rewritten(bound, 0);  // removed or written by the patch
  for (std::uint32_t i = 0; i < patch.removed_.size(); ++i) rewritten[patch.removed_[i]] = 1;
  for (std::uint32_t i = 0; i < patch.key_.size(); ++i) rewritten[patch.key_[i]] = 1;
  std::vector<std::uint32_t> next(bound, kNone);  // the entry written just after a key
  std::uint32_t first = kNone;
  std::uint32_t expected = 0;
  const auto follow = [&](std::uint32_t before, std::uint32_t entry) {
    std::uint32_t& slot = before == kNone ? first : next[before];
    if (slot != kNone) throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
    slot = entry;
    ++expected;
  };
  const auto rows = static_cast<std::uint32_t>(key_.size());
  std::vector<std::uint32_t> rowOf(bound, kNone);  // a key's row in this version
  for (std::uint32_t e = 0; e < rows; ++e) rowOf[key_[e]] = e;
  for (std::uint32_t e = 0; e < rows; ++e)
    if (rewritten[key_[e]] == 0) follow(e == 0 ? kNone : key_[e - 1], e);
  for (std::uint32_t i = 0; i < patch.key_.size(); ++i) {
    std::uint32_t before = kNone;
    if (!patch.writtenBefore(i, before)) {  // the same key before it as here
      const std::uint32_t row = rowOf[patch.key_[i]];
      if (row == kNone) throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
      before = row == 0 ? kNone : key_[row - 1];
    }
    follow(before, kWritten | i);
  }

  Snapshot moved;
  moved.key_.reserve(expected);
  moved.kind_.reserve(expected);
  moved.parent_.reserve(expected);
  moved.valueEnd_.reserve(expected);
  for (std::uint32_t entry = first; entry != kNone;) {
    if (moved.key_.size() == expected) throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
    std::uint32_t key;
    if ((entry & kWritten) != 0) {
      const std::uint32_t i = entry & ~kWritten;
      key = patch.key_[i];
      moved.key_.push_back(key);
      std::vector<std::pair<std::uint32_t, std::uint32_t>> earlier;
      if (patch.writtenWhole(i)) {
        moved.kind_.push_back(patch.writtenKind(i));
        moved.parent_.push_back(patch.writtenParent(i));
      } else {
        const std::uint32_t row = rowOf[key];
        if (row == kNone) throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
        moved.kind_.push_back(kind_[row]);
        moved.parent_.push_back(parent_[row]);
        for (std::uint32_t v = row == 0 ? 0 : valueEnd_[row - 1]; v < valueEnd_[row]; ++v)
          earlier.emplace_back(valueField_[v], valueText_[v]);
      }
      for (const auto& [field, text] : patch.valuesOf(i, earlier)) {
        moved.valueField_.push_back(field);
        moved.valueText_.push_back(text);
      }
    } else {
      key = key_[entry];
      moved.key_.push_back(key);
      moved.kind_.push_back(kind_[entry]);
      moved.parent_.push_back(parent_[entry]);
      for (std::uint32_t v = entry == 0 ? 0 : valueEnd_[entry - 1]; v < valueEnd_[entry]; ++v) {
        moved.valueField_.push_back(valueField_[v]);
        moved.valueText_.push_back(valueText_[v]);
      }
    }
    moved.valueEnd_.push_back(static_cast<std::uint32_t>(moved.valueText_.size()));
    entry = next[key];
  }
  if (moved.key_.size() != expected) throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
  key_ = std::move(moved.key_);
  kind_ = std::move(moved.kind_);
  parent_ = std::move(moved.parent_);
  valueEnd_ = std::move(moved.valueEnd_);
  valueField_ = std::move(moved.valueField_);
  valueText_ = std::move(moved.valueText_);
  for (auto* ids : {&key_, &kind_, &parent_, &valueEnd_, &valueField_, &valueText_}) ids->shrink_to_fit();
}

void Snapshot::advanceRelations(const Patch& patch) {
  std::vector<Relation> gone, come;
  for (std::uint32_t at = 0; at < patch.relation_.size(); at += 5)
    (patch.relation_[at] == 0 ? gone : come)
        .push_back({patch.relation_[at + 1], patch.relation_[at + 2], patch.relation_[at + 3], patch.relation_[at + 4]});
  if (gone.empty() && come.empty()) return;
  std::vector<std::uint32_t> taken(gone.size(), 0);  // per first equal record, how many of its run are taken
  std::vector<Relation> kept;
  kept.reserve(relation_.size() + come.size());
  for (const Relation& relation : relation_) {
    const auto [lo, hi] = std::equal_range(gone.begin(), gone.end(), relation);
    const auto run = static_cast<std::size_t>(lo - gone.begin());
    if (lo != hi && taken[run] < static_cast<std::uint32_t>(hi - lo)) {
      ++taken[run];
      continue;
    }
    kept.push_back(relation);
  }
  if (kept.size() + gone.size() != relation_.size())
    throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
  kept.insert(kept.end(), come.begin(), come.end());
  relation_ = std::move(kept);
  relation_.shrink_to_fit();
}

void Snapshot::advanceFindings(const Patch& patch) {
  std::vector<Finding> gone, come;
  for (std::uint32_t at = 0, bound = 0; at < patch.finding_.size(); at += 7) {
    const std::uint32_t count = patch.finding_[at + 6];
    Finding finding(patch.finding_.data() + at + 1, patch.finding_.data() + at + 6);
    for (std::uint32_t i = 0; i < count; ++i) finding.push_back(patch.bound_[bound + i]);
    (patch.finding_[at] == 0 ? gone : come).push_back(std::move(finding));
    bound += count;
  }
  if (gone.empty() && come.empty()) return;
  std::vector<std::uint32_t> taken(gone.size(), 0);
  std::vector<Finding> kept;
  kept.reserve(finding_.size() + come.size());
  for (Finding& finding : finding_) {
    const auto [lo, hi] = std::equal_range(gone.begin(), gone.end(), finding);
    const auto run = static_cast<std::size_t>(lo - gone.begin());
    if (lo != hi && taken[run] < static_cast<std::uint32_t>(hi - lo)) {
      ++taken[run];
      continue;
    }
    kept.push_back(std::move(finding));
  }
  if (kept.size() + gone.size() != finding_.size())
    throw std::invalid_argument("Snapshot::advance: a patch not taken from this version");
  for (Finding& finding : come) kept.push_back(std::move(finding));
  finding_ = std::move(kept);
  finding_.shrink_to_fit();
}

void Snapshot::write(const Strings& names, FactBase& out_facts) const {
  if (out_facts.sealed() || out_facts.kinds() != 0 || out_facts.relationKinds() != 0 || out_facts.entities() != 0 ||
      out_facts.relations() != 0 || out_facts.findings() != 0)
    throw std::invalid_argument("Snapshot::write: a version already written to");
  for (std::size_t k = 0; k < kindWord_.size(); ++k)
    out_facts.kind(names.view(kindWord_[k]), static_cast<Perspective>(kindShape_[k] >> 4),
                   static_cast<Containment>(kindShape_[k] & 0xF));
  for (std::size_t r = 0; r < relationWord_.size(); ++r)
    out_facts.relationKind(names.view(relationWord_[r]), relationDerived_[r] != 0);
  for (std::size_t f = 0; f < fieldWord_.size(); ++f)
    out_facts.field(names.view(fieldKind_[f]), names.view(fieldWord_[f]), static_cast<FieldClass>(fieldClass_[f]));
  std::string joined;  // a place joined back, or a text unescaped
  for (std::size_t e = 0; e < key_.size(); ++e) {
    const std::uint32_t row = out_facts.entity(names.view(key_[e]), names.view(kind_[e]), textOf(names, parent_[e]));
    const std::uint32_t kind = out_facts.kindOf(row);
    for (std::uint32_t v = e == 0 ? 0 : valueEnd_[e - 1]; v < valueEnd_[e]; ++v)
      out_facts.value(row, out_facts.fieldOf(kind, names.view(valueField_[v])), PlaceText::text(names, valueText_[v], joined));
  }
  for (const Relation& relation : relation_)
    out_facts.relation(names.view(relation[0]), names.view(relation[1]), names.view(relation[2]),
                       textOf(names, relation[3]));
  for (const Finding& finding : finding_) {
    std::vector<std::string_view> bound;
    for (std::size_t i = 5; i < finding.size(); ++i) bound.push_back(names.view(finding[i]));
    out_facts.finding(textOf(names, finding[0]), textOf(names, finding[1]), textOf(names, finding[2]), bound,
                      textOf(names, finding[3]),
                      finding[4] == kNone ? std::string_view() : PlaceText::text(names, finding[4], joined));
  }
  if (!frame_.empty()) {
    Frame frame{std::string(textOf(names, frame_[0])), std::string(textOf(names, frame_[1])),
                std::string(textOf(names, frame_[2])), {}};
    for (std::size_t i = 3; i < frame_.size(); ++i) frame.roots.emplace_back(names.view(frame_[i]));
    out_facts.frame(std::move(frame));
  }
  out_facts.seal();
}

std::size_t Snapshot::bytes() const noexcept {
  std::size_t total = sizeof(Snapshot);
  for (const auto* ids : {&kindWord_, &relationWord_, &fieldKind_, &fieldWord_, &key_, &kind_, &parent_, &valueEnd_,
                          &valueField_, &valueText_, &frame_})
    total += ids->capacity() * sizeof(std::uint32_t);
  for (const auto* bytes : {&kindShape_, &relationDerived_, &fieldClass_}) total += bytes->capacity();
  total += relation_.capacity() * sizeof(Relation);
  for (const Finding& finding : finding_) total += finding.capacity() * sizeof(std::uint32_t);
  return total + finding_.capacity() * sizeof(Finding);
}

std::uint32_t Snapshot::idOf(Strings& out_names, std::string_view text, bool emptyIsNone) {
  return emptyIsNone && text.empty() ? kNone : out_names.intern(text);
}

std::string_view Snapshot::textOf(const Strings& names, std::uint32_t id) {
  return id == kNone ? std::string_view() : names.view(id);
}

}  // namespace delta
}  // namespace core
}  // namespace drift
