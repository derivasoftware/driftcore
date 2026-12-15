#include "drift/core/rules/Facts.hpp"

#include <algorithm>
#include <string_view>

#include "drift/core/memory/Column.hpp"

namespace drift {
namespace core {
namespace rules {

using drift::core::facts::FactBase;
using Ids = drift::core::memory::Column<std::uint32_t>;

Facts::Facts(const FactBase& base, FactWords words, Descent descent)
    : base_(base), words_(std::move(words)), descent_(std::move(descent)) {}

void Facts::index() {
  if (read_) throw std::logic_error("the facts are read once: a binding points into them");
  if (!base_.sealed()) throw std::logic_error("the facts read a sealed base");
  read_ = true;
  indexNames();
  indexTree();
  indexKinds();
  indexRelations();
  countHeld();
  for (std::uint32_t e = 0; e < base_.entities(); ++e)
    for (const auto& [field, text] : base_.values(e)) {
      const std::string name(base_.fieldName(field));
      if (!word(name)) writtenFields_.insert(name);
    }
}

// Every name once, sorted (CST-00710-1): each entity's key and each end of a relation, declared or not. What holds what
// is among them: a holder is an entity or the end of a containment.
void Facts::indexNames() {
  names_.reserve(base_.entities());
  for (std::uint32_t e = 0; e < base_.entities(); ++e) names_.emplace_back(base_.key(e));
  for (std::uint32_t r = 0; r < base_.relations(); ++r) {
    names_.emplace_back(base_.from(r));
    names_.emplace_back(base_.to(r));
  }
  std::sort(names_.begin(), names_.end());
  names_.erase(std::unique(names_.begin(), names_.end()), names_.end());
  names_.shrink_to_fit();  // never grows again: a name's place is its id
  ids_.reserve(names_.size());
  for (std::uint32_t i = 0; i < names_.size(); ++i) ids_.emplace(names_[i], i);
}

// What holds what, as the tool's tree has it: each containment in the order written, the first holder of each held one
// kept, and a loop refused; then each declared entity no containment holds, in the order of the names, held by the
// parent it was written in when the base holds that parent and no loop comes of it.
void Facts::indexTree() {
  const auto n = static_cast<std::uint32_t>(names_.size());
  parent_.assign(n, kNone);
  const auto above = [this, n](std::uint32_t start, std::uint32_t id) {
    std::uint32_t steps = 0;
    for (std::uint32_t at = start; parent_[at] != kNone && steps++ < n; at = parent_[at])
      if (parent_[at] == id) return true;
    return start == id;
  };
  Ids from;
  Ids to;
  const std::uint32_t contains = base_.relationKindNamed(words_.contains);
  for (std::uint32_t r = 0; contains != FactBase::none() && r < base_.relations(); ++r) {
    if (base_.relationKindOf(r) != contains) continue;
    const std::uint32_t outer = ids_.at(base_.from(r)), inner = ids_.at(base_.to(r));
    if (parent_[inner] != kNone || above(outer, inner)) continue;
    parent_[inner] = outer;
    from.push(outer);
    to.push(inner);
  }
  for (std::uint32_t id = 0; id < n; ++id) {
    const std::uint32_t row = entity(names_[id]);
    if (row == FactBase::none() || parent_[id] != kNone || base_.valueOf(row, words_.expected)) continue;
    const std::string_view scope = base_.parentKey(row);
    if (scope.empty() || scope == names_[id] || base_.entityOf(scope) == FactBase::none()) continue;
    const std::uint32_t outer = ids_.at(scope);
    if (above(outer, id)) continue;
    parent_[id] = outer;
    from.push(outer);
    to.push(id);
  }
  children_.build(n, from, to);
}

// The declared entities of each kind, the kinds numbered as their first entity comes in the order of the names; then
// each base kind the tool lends holds the entities of every kind under it, its members merged in the order of the
// names (DS-1201).
void Facts::indexKinds() {
  const auto n = static_cast<std::uint32_t>(names_.size());
  for (std::uint32_t id = 0; id < n; ++id) {
    const std::uint32_t row = entity(names_[id]);
    if (row == FactBase::none() || base_.valueOf(row, words_.expected)) continue;
    const auto kind = kindIndex_.emplace(std::string(base_.kindName(base_.kindOf(row))), static_cast<int>(kinds_.size()));
    if (kind.second) {
      kinds_.emplace_back();
      kinds_.back().bits = drift::core::memory::Bitset(n);
    }
    KindFacts& of = kinds_[static_cast<std::size_t>(kind.first->second)];
    of.members.push_back(&names_[id]);
    of.bits.set(id);
  }
  const std::size_t flat = kinds_.size();
  std::vector<drift::core::memory::Bitset> own;  // each flat kind's own bits, before any base takes them in
  own.reserve(flat);
  for (std::size_t k = 0; k < flat; ++k) own.push_back(kinds_[k].bits);
  for (const auto& [base, unders] : descent_) {
    drift::core::memory::Bitset bits(n);
    bool any = false;
    const auto take = [&](const std::string& kind) {
      const auto it = kindIndex_.find(kind);
      if (it == kindIndex_.end() || static_cast<std::size_t>(it->second) >= flat) return;
      bits.unite(own[static_cast<std::size_t>(it->second)]);
      any = true;
    };
    take(base);
    for (const std::string& under : unders) take(under);
    if (!any) continue;
    const auto kind = kindIndex_.emplace(base, static_cast<int>(kinds_.size()));
    if (kind.second) kinds_.emplace_back();
    KindFacts& of = kinds_[static_cast<std::size_t>(kind.first->second)];
    of.members.clear();
    bits.forEach([&](std::uint32_t id) { of.members.push_back(&names_[id]); });
    of.bits = std::move(bits);
  }
}

// Every relation both ways, numbered as each first comes in the order written; a relation the tool reads as its
// containment that holds nothing (a capture) is one of the containment's pairs to a rule.
void Facts::indexRelations() {
  const auto n = static_cast<std::uint32_t>(names_.size());
  std::vector<std::pair<Ids, Ids>> ends;
  std::vector<int> byKind(base_.relationKinds(), -1);
  for (std::uint32_t r = 0; r < base_.relations(); ++r) {
    const std::uint32_t kind = base_.relationKindOf(r);
    if (byKind[kind] < 0) {
      std::string name(base_.relationKindName(kind));
      if (!words_.captures.empty() && name == words_.captures) name = words_.contains;
      const auto relation = relationIndex_.emplace(name, static_cast<int>(ends.size()));
      if (relation.second) ends.emplace_back();
      byKind[kind] = relation.first->second;
    }
    auto& of = ends[static_cast<std::size_t>(byKind[kind])];
    of.first.push(ids_.at(base_.from(r)));
    of.second.push(ids_.at(base_.to(r)));
  }
  relations_.resize(ends.size());
  for (std::size_t r = 0; r < ends.size(); ++r) {
    relations_[r].forward.build(n, ends[r].first, ends[r].second);
    relations_[r].backward.build(n, ends[r].second, ends[r].first);
  }
}

// Counts what each name holds at any depth, from the children (REQ-00717-1): an estimate that stops, never wraps.
void Facts::countHeld() {
  const std::uint32_t n = children_.nodes();
  held_.assign(n, 0);
  std::vector<bool> met(n, false);
  std::vector<std::pair<std::uint32_t, bool>> stack;  // an id, and whether all it holds is counted
  for (std::uint32_t start = 0; start < n; ++start) {
    if (!met[start]) stack.emplace_back(start, false);
    while (!stack.empty()) {
      const auto [at, counted] = stack.back();
      stack.pop_back();
      if (counted) {
        std::uint64_t held = 0;
        for (const std::uint32_t child : children_.targets(at)) held += std::uint64_t{1} + held_[child];
        held_[at] = static_cast<std::uint32_t>(std::min<std::uint64_t>(held, kNone));
      } else if (!met[at]) {
        met[at] = true;
        stack.emplace_back(at, true);
        for (const std::uint32_t child : children_.targets(at))
          if (!met[child]) stack.emplace_back(child, false);
      }
    }
  }
}

std::uint32_t Facts::idOf(const std::string* name) const {
  if (kept(name)) return static_cast<std::uint32_t>(name - names_.data());
  const auto at = ids_.find(*name);
  return at == ids_.end() ? kNone : at->second;
}

const std::string* Facts::placeOf(const std::string* name) const {
  const std::uint32_t id = idOf(name);
  if (id != kNone) return &names_[id];
  const auto other = others_.find(*name);
  return other == others_.end() ? nullptr : &*other;
}

const std::string* Facts::keep(const std::string& name) {
  const std::uint32_t id = idOf(&name);
  return id == kNone ? &*others_.insert(name).first : &names_[id];
}

bool Facts::constant(const std::string& owner, const std::string& written, std::string& out_identity) const {
  const std::string* identity = constantOf(owner, written);
  if (!identity) return false;
  out_identity = *identity;
  return true;
}

bool Facts::derive(const std::string& definition, std::vector<const std::string*> tuple) {
  growing();
  for (const std::string*& name : tuple)
    if (!kept(name)) name = keep(*name);
  return extension_.try_emplace(definition, names_).first->second.insert(tuple);
}

void Facts::deriveRows(const std::string& definition, const std::string* const* rows, std::size_t count, std::size_t arity) {
  if (count == 0) return;
  growing();
  Extension& extension = extension_.try_emplace(definition, names_).first->second;
  std::vector<const std::string*> tuple;
  for (std::size_t k = 0; k < count; ++k) {
    tuple.assign(rows + k * arity, rows + (k + 1) * arity);
    for (const std::string*& name : tuple)
      if (!kept(name)) name = keep(*name);
    extension.insert(tuple);
  }
}

std::string Facts::valueOf(std::uint32_t row, const std::string& field) const {
  const auto value = base_.valueOf(row, field);
  return value ? std::string(*value) : std::string();
}

bool Facts::word(const std::string& field) const {
  const auto starts = [&field](const std::string& prefix) {
    return !prefix.empty() && field.compare(0, prefix.size(), prefix) == 0;
  };
  return field == words_.name || field == words_.flags || field == words_.expected || field == words_.location ||
         starts(words_.param) || starts(words_.arg);
}

std::string Facts::fieldOf(const std::string& id, const std::string& field) const {
  const std::uint32_t row = entity(id);
  if (row == FactBase::none()) return "";
  if (field == "name") return valueOf(row, words_.name);
  if (field == "id") return id;
  return word(field) ? "" : valueOf(row, field);
}

std::string Facts::propertyOf(const std::string& id, const std::string& property) const {
  const std::uint32_t row = entity(id);
  if (row == FactBase::none()) return "";
  if (property == "kind") return std::string(base_.kindName(base_.kindOf(row)));
  return property == "name" ? valueOf(row, words_.name) : id;
}

bool Facts::flagged(const std::string& id, const std::string& flag) const {
  const std::uint32_t row = entity(id);
  if (row == FactBase::none()) return false;
  const auto flags = base_.valueOf(row, words_.flags);
  if (!flags) return false;
  std::string_view rest = *flags;
  while (true) {
    const std::size_t cut = rest.find(words_.flagSeparator);
    if (rest.substr(0, cut) == flag) return true;
    if (cut == std::string_view::npos) return false;
    rest.remove_prefix(cut + 1);
  }
}

std::vector<std::pair<std::string, std::string>> Facts::argsTo(const std::string& call) const {
  std::vector<std::pair<std::string, std::string>> out;
  const std::string* target = nullptr;
  eachTarget(relationIndex(words_.calls), &call, [&target](const std::string* to) {
    target = to;  // the first it calls
    return false;
  });
  const std::uint32_t message = target ? entity(call) : FactBase::none();
  const std::uint32_t op = target ? entity(*target) : FactBase::none();
  if (message == FactBase::none() || op == FactBase::none()) return out;
  for (std::size_t i = 0;; ++i) {
    const auto param = base_.valueOf(op, words_.param + std::to_string(i));
    const auto arg = base_.valueOf(message, words_.arg + std::to_string(i));
    if (!param || !arg) return out;
    out.emplace_back(std::string(*param), std::string(*arg));
  }
}

std::string Facts::scopeOf(const std::string& id) const {
  const std::uint32_t row = entity(id);
  return row == FactBase::none() ? "" : std::string(base_.parentKey(row));
}

bool Facts::declared(const std::string& id) const {
  const std::uint32_t row = entity(id);
  return row != FactBase::none() && !base_.valueOf(row, words_.expected);
}

bool Facts::written(const std::string& field, const std::string& value) const {
  if (word(field)) return false;
  for (std::uint32_t e = 0; e < base_.entities(); ++e) {
    const auto found = base_.valueOf(e, field);
    if (found && *found == value) return true;
  }
  return false;
}

bool Facts::holds(const std::string& rule) const {
  if (!callbacks_.holds) throw std::logic_error("the facts were given no record of what holds");
  return callbacks_.holds(rule);
}

bool Facts::intoUnread(const std::string& written) const {
  if (!callbacks_.intoUnread) throw std::logic_error("the facts were given no record of what was not read");
  return callbacks_.intoUnread(written);
}

template <class Visit>
void Facts::eachBoxAround(const std::string& inner, Visit&& visit) const {
  const std::string* up = parentOf(&inner);
  if (!up) {  // held by no containment: in the box it was written in (DS-268)
    std::string box = scopeOf(inner);
    while (!box.empty() && words_.scopeMarks.find(box.back()) != std::string::npos) box.pop_back();
    if (box.empty() || !visit(box)) return;
    up = parentOf(&box);
  }
  for (; up; up = parentOf(up))
    if (!visit(*up)) return;
}

const std::vector<const std::string*>& Facts::ofKindIn(const std::string& kind, const std::string& scope) const {
  static const std::vector<const std::string*> none;
  auto boxes = inBox_.find(kind);
  if (boxes == inBox_.end()) {
    boxes = inBox_.emplace(kind, std::map<std::string, std::vector<const std::string*>>()).first;
    for (const std::string* entity : ofKind(kind))
      eachBoxAround(*entity, [&](const std::string& box) {
        boxes->second[box].push_back(entity);
        return true;
      });
  }
  const auto found = boxes->second.find(scope);
  return found == boxes->second.end() ? none : found->second;
}

bool Facts::contains(const std::string& outer, const std::string& inner) const {
  bool found = false;
  eachBoxAround(inner, [&](const std::string& box) { return !(found = box == outer); });
  return found;
}

}  // namespace rules
}  // namespace core
}  // namespace drift
