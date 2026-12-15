#include "drift/core/viewer/DeltaOverlay.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "drift/core/delta/Happened.hpp"
#include "drift/core/delta/Merge.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/Rule.hpp"

namespace drift {
namespace core {
namespace viewer {

using drift::core::delta::FindingChange;
using drift::core::delta::Happened;
using drift::core::delta::Pair;
using drift::core::delta::RelationChange;
using drift::core::delta::Rule;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;

DeltaOverlay DeltaOverlay::of(const FactBase& before, const FactBase& after, const drift::core::delta::ModelDelta& delta,
                              const drift::core::delta::Correspondence* pairs, drift::core::delta::Tick from,
                              drift::core::delta::Tick to, const std::string& nameField) {
  DeltaOverlay out;
  out.from_ = std::move(from);
  out.to_ = std::move(to);
  std::set<std::string> added(delta.added.begin(), delta.added.end());
  std::set<std::string> removed(delta.removed.begin(), delta.removed.end());
  if (pairs != nullptr) {
    // a key the ladder paired with another reads as one entity renamed, not one gone and one new
    for (const Pair& p : pairs->pairs()) {
      if (p.before == p.after) continue;
      Mark m = entity(after, p.after, p.rule == Rule::Lineage ? "revised" : "renamed", nameField);
      m.fields = fieldsChanged(before, p.before, after, p.after, *pairs, nameField);  // renamed and changed: both on its one mark
      m.was = {p.before};
      m.rule = std::string(p.ruleName());
      m.proposed = p.proposed;
      added.erase(p.after);
      removed.erase(p.before);
      out.marks_.push_back(std::move(m));
    }
    for (const auto& merge : pairs->merges()) {
      for (const std::string& key : merge.after) {
        Mark m = entity(after, key, "merged", nameField);
        m.was = merge.before;
        m.rule = std::string(merge.ruleName());
        m.proposed = merge.proposed;
        added.erase(key);
        out.marks_.push_back(std::move(m));
      }
      for (const std::string& key : merge.before) removed.erase(key);
    }
  }
  // one mark per key. A key the ladder paired or merged into keeps its pair's mark and fields: what Print says of that
  // key compares whatever held it before (two keys swapping), not the entity it now is. A key that changed and moved
  // is changed, its parent one of its fields
  std::map<std::string, std::size_t> marked;
  for (std::size_t i = 0; i < out.marks_.size(); ++i) marked.emplace(out.marks_[i].key, i);
  const std::size_t paired = out.marks_.size();
  const auto mark = [&](Mark m) {
    const auto at = marked.find(m.key);
    if (at == marked.end()) {
      marked.emplace(m.key, out.marks_.size());
      out.marks_.push_back(std::move(m));
      return;
    }
    if (at->second < paired) return;
    std::vector<std::string>& fields = out.marks_[at->second].fields;
    for (std::string& f : m.fields)
      if (std::find(fields.begin(), fields.end(), f) == fields.end()) fields.push_back(std::move(f));
    std::sort(fields.begin(), fields.end());
  };
  for (const std::string& key : added) mark(entity(after, key, "added", nameField));
  for (const auto& change : delta.changed) {
    Mark m = entity(after, change.key, "changed", nameField);
    m.fields = change.fields;
    mark(std::move(m));
  }
  for (const std::string& key : delta.moved) {
    Mark m = entity(after, key, "moved", nameField);
    if (marked.count(key)) m.fields = {"parent"};  // changed and moved: changed, and its parent changed too
    mark(std::move(m));
  }
  for (const std::string& key : removed) mark(entity(before, key, "removed", nameField));
  std::sort(out.marks_.begin(), out.marks_.end(), [](const Mark& a, const Mark& b) { return a.key < b.key; });
  for (const auto& [list, word] : {std::pair{&delta.relationsAdded, "added"}, std::pair{&delta.relationsRemoved, "removed"}})
    for (const RelationChange& r : *list) out.links_.push_back({r.from, r.kind, r.to, word});
  std::sort(out.links_.begin(), out.links_.end(), [](const LinkMark& a, const LinkMark& b) {
    return std::tie(a.from, a.kind, a.to, a.mark) < std::tie(b.from, b.kind, b.to, b.mark);
  });
  out.findingsAdded_ = delta.findingsAdded;
  out.findingsChanged_ = delta.findingsChanged;
  out.findingsRemoved_ = delta.findingsRemoved;
  out.count();
  return out;
}

void DeltaOverlay::history(drift::core::delta::History history) {
  std::string key = history.key;
  histories_[std::move(key)] = std::move(history);
}

// an entity as the version holding it says: its kind, perspective, parent and name; a key it holds no more keeps only
// its key and mark
Mark DeltaOverlay::entity(const FactBase& facts, const std::string& key, const std::string& mark, const std::string& nameField) {
  Mark m;
  m.key = key;
  m.mark = mark;
  const std::uint32_t row = facts.entityOf(key);
  if (row == FactBase::none()) return m;
  const std::uint32_t kind = facts.kindOf(row);
  m.kind = std::string(facts.kindName(kind));
  m.perspective = perspectiveName(facts.perspectiveOf(kind));
  m.parent = std::string(facts.parentKey(row));
  if (const auto name = facts.valueOf(row, nameField)) m.name = std::string(*name);
  return m;
}

// what differs between a key in the version before and its pair in the version after, as Print reads an entity: its
// kind, its parent (followed through the pairs, so a parent renamed with it is the same parent) and its content
// fields (every field but the cosmetic ones); its name, the field the tool names it in, is the rename itself, so it is
// not one of them
std::vector<std::string> DeltaOverlay::fieldsChanged(const FactBase& before, const std::string& beforeKey, const FactBase& after,
                                                     const std::string& afterKey, const drift::core::delta::Correspondence& pairs,
                                                     const std::string& nameField) {
  const std::uint32_t was = before.entityOf(beforeKey);
  const std::uint32_t is = after.entityOf(afterKey);
  if (was == FactBase::none() || is == FactBase::none()) return {};
  std::vector<std::string> out;
  if (before.kindName(before.kindOf(was)) != after.kindName(after.kindOf(is))) out.push_back("kind");
  const std::string_view parentWas = before.parentKey(was);
  const auto parentNow = parentWas.empty() ? std::optional<std::string_view>{} : pairs.followed(parentWas);
  if (after.parentKey(is) != parentNow.value_or(parentWas)) out.push_back("parent");
  const auto content = [&nameField](const FactBase& facts, std::uint32_t row) {
    std::map<std::string, std::string> out;
    for (const auto& [field, text] : facts.values(row))
      if (facts.classOf(field) != drift::core::facts::FieldClass::Cosmetic &&
          facts.classOf(field) != drift::core::facts::FieldClass::Restated && facts.fieldName(field) != nameField)
        out[std::string(facts.fieldName(field))] = std::string(text);
    return out;
  };
  const std::map<std::string, std::string> a = content(before, was);
  const std::map<std::string, std::string> b = content(after, is);
  std::set<std::string> names;
  for (const auto& [name, text] : a) names.insert(name);
  for (const auto& [name, text] : b) names.insert(name);
  for (const std::string& name : names) {
    const auto x = a.find(name);
    const auto y = b.find(name);
    if (x == a.end() || y == b.end() || x->second != y->second) out.push_back(name);
  }
  std::sort(out.begin(), out.end());
  return out;
}

// what the change did, by mark and by perspective, on the tick after
void DeltaOverlay::count() {
  std::map<std::string, std::uint32_t> byMark, byPerspective;
  for (const Mark& m : marks_) {
    ++byMark[m.mark];
    if (!m.perspective.empty()) ++byPerspective[m.perspective];
  }
  const std::uint32_t findings =
      static_cast<std::uint32_t>(findingsAdded_.size() + findingsChanged_.size() + findingsRemoved_.size());
  if (findings > 0) byMark["findings"] = findings;
  to_.counts.assign(byMark.begin(), byMark.end());
  to_.perspectives.assign(byPerspective.begin(), byPerspective.end());
}

std::string DeltaOverlay::perspectiveName(Perspective perspective) {
  switch (perspective) {
    case Perspective::Static:
      return "static";
    case Perspective::Dynamic:
      return "dynamic";
    case Perspective::Logic:
      return "logic";
    case Perspective::View:
      return "view";
  }
  return "";
}

std::string DeltaOverlay::happenedName(Happened happened) {
  switch (happened) {
    case Happened::Added:
      return "added";
    case Happened::Changed:
      return "changed";
    case Happened::Moved:
      return "moved";
    case Happened::Removed:
      return "removed";
    case Happened::Matched:
      return "matched";
  }
  return "";
}

void DeltaOverlay::emit(drift::core::emit::ISink& sink) const {
  sink.beginRecord();
  sink.field("after");
  tick(sink, to_);
  sink.field("before");
  tick(sink, from_);
  sink.field("findings").beginRecord();
  sink.field("added");
  findings(sink, findingsAdded_);
  sink.field("changed");
  findings(sink, findingsChanged_);
  sink.field("removed");
  findings(sink, findingsRemoved_);
  sink.endRecord();
  sink.field("histories").beginRecord();
  for (const auto& [key, history] : histories_) {
    sink.field(key).beginList();
    for (const auto& e : history.events) {
      sink.beginRecord();
      sink.field("fields");
      words(sink, e.fields);
      sink.field("happened").value(happenedName(e.happened));
      sink.field("key").value(e.key);
      sink.field("proposed").boolean(e.proposed);
      sink.field("revision").value(e.revision);
      sink.field("rule").value(e.rule);
      sink.field("step").integer(e.step);
      sink.endRecord();
    }
    sink.endList();
  }
  sink.endRecord();
  sink.field("links").beginList();
  for (const LinkMark& l : links_) {
    sink.beginRecord();
    sink.field("from").value(l.from);
    sink.field("kind").value(l.kind);
    sink.field("mark").value(l.mark);
    sink.field("to").value(l.to);
    sink.endRecord();
  }
  sink.endList();
  sink.field("marks").beginList();
  for (const Mark& m : marks_) {
    sink.beginRecord();
    sink.field("fields");
    words(sink, m.fields);
    sink.field("key").value(m.key);
    sink.field("kind").value(m.kind);
    sink.field("mark").value(m.mark);
    sink.field("name").value(m.name);
    sink.field("parent").value(m.parent);
    sink.field("perspective").value(m.perspective);
    sink.field("proposed").boolean(m.proposed);
    sink.field("rule").value(m.rule);
    sink.field("was");
    words(sink, m.was);
    sink.endRecord();
  }
  sink.endList();
  sink.endRecord();
}

void DeltaOverlay::tick(drift::core::emit::ISink& sink, const drift::core::delta::Tick& tick) {
  sink.beginRecord();
  sink.field("author").value(tick.author);
  sink.field("breaking").boolean(tick.breaking);
  sink.field("counts").beginRecord();
  for (const auto& [word, n] : tick.counts) sink.field(word).integer(n);
  sink.endRecord();
  sink.field("date").value(tick.date);
  sink.field("perspectives").beginRecord();
  for (const auto& [word, n] : tick.perspectives) sink.field(word).integer(n);
  sink.endRecord();
  sink.field("revision").value(tick.revision);
  sink.field("title").value(tick.title);
  sink.endRecord();
}

void DeltaOverlay::findings(drift::core::emit::ISink& sink, const std::vector<FindingChange>& findings) {
  sink.beginList();
  for (const FindingChange& f : findings) {
    sink.beginRecord();
    sink.field("bound");
    words(sink, f.bound);
    sink.field("cause").value(f.cause);
    sink.field("code").value(f.code);
    sink.field("count").integer(f.count);
    sink.field("keys");
    words(sink, f.keys);
    sink.field("message").value(f.message);
    sink.field("severity").value(f.severity);
    sink.field("subject").value(f.subject);
    if (!f.wasMessage.empty() || !f.wasSeverity.empty()) {
      sink.field("wasMessage").value(f.wasMessage);
      sink.field("wasSeverity").value(f.wasSeverity);
    }
    sink.endRecord();
  }
  sink.endList();
}

void DeltaOverlay::words(drift::core::emit::ISink& sink, const std::vector<std::string>& words) {
  sink.beginList();
  for (const std::string& w : words) sink.value(w);
  sink.endList();
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
