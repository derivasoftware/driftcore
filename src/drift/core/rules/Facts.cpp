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
}

// Every name once, sorted (CST-00710-1): each entity's key and each end of a relation, declared or not. What holds what
// is among them: a holder is an entity or the end of a containment.
//
// By the base's own ids (DS-1208): each text the base holds is marked once, however often it is met; the keys come in
// the order the tool wrote them, sorted already when it writes them sorted, so only what is out of order, or an end no
// entity declares, is sorted and merged in. Then the flags and expectedness each entity writes are read once.
void Facts::indexNames() {
  const drift::core::memory::Strings& texts = base_.names();
  std::vector<bool> met(texts.size(), false);
  std::vector<std::uint32_t> inOrder;  // keys as written while they sort; then the rest, to sort
  std::vector<std::uint32_t> rest;
  inOrder.reserve(base_.entities());
  const auto meet = [&](std::uint32_t text) {
    if (met[text]) return;
    met[text] = true;
    if (!inOrder.empty() && rest.empty() && texts.view(inOrder.back()) < texts.view(text))
      inOrder.push_back(text);
    else if (inOrder.empty() && rest.empty())
      inOrder.push_back(text);
    else
      rest.push_back(text);
  };
  for (std::uint32_t e = 0; e < base_.entities(); ++e) meet(base_.keyId(e));
  for (std::uint32_t r = 0; r < base_.relations(); ++r) meet(base_.fromId(r)), meet(base_.toId(r));
  const auto before = [&texts](std::uint32_t a, std::uint32_t b) { return texts.view(a) < texts.view(b); };
  std::sort(rest.begin(), rest.end(), before);
  std::vector<std::uint32_t> order(inOrder.size() + rest.size());
  std::merge(inOrder.begin(), inOrder.end(), rest.begin(), rest.end(), order.begin(), before);
  byNameId_.assign(texts.size(), kNone);
  names_.reserve(order.size());
  for (const std::uint32_t text : order) {
    byNameId_[text] = static_cast<std::uint32_t>(names_.size());
    names_.emplace_back(texts.view(text));
  }
  ids_.reserve(names_.size());
  for (std::uint32_t i = 0; i < names_.size(); ++i) ids_.emplace(names_[i], i);
  const auto n = static_cast<std::uint32_t>(names_.size());
  expected_ = drift::core::memory::Bitset(n);
  std::vector<std::uint32_t> expectedOf(base_.kinds(), FactBase::none()), flagsOf(base_.kinds(), FactBase::none());
  for (std::uint32_t kind = 0; kind < base_.kinds(); ++kind) {
    expectedOf[kind] = base_.fieldOf(kind, words_.expected);
    flagsOf[kind] = base_.fieldOf(kind, words_.flags);
  }
  std::vector<bool> written(base_.fields(), false);  // which fields are written: each field once, not each value
  for (std::uint32_t e = 0; e < base_.entities(); ++e) {
    const std::uint32_t id = byNameId_[base_.keyId(e)];
    const std::uint32_t kind = base_.kindOf(e);
    for (const auto& [field, text] : base_.values(e)) {
      written[field] = true;
      if (field == expectedOf[kind]) {
        expected_.set(id);
      } else if (field == flagsOf[kind]) {
        std::string_view rest = text;
        while (!rest.empty()) {
          const std::size_t cut = rest.find(words_.flagSeparator);
          auto& bits = flags_.try_emplace(std::string(rest.substr(0, cut)), n).first->second;
          bits.set(id);
          if (cut == std::string_view::npos) break;
          rest.remove_prefix(cut + 1);
        }
      }
    }
  }
  for (std::uint32_t field = 0; field < base_.fields(); ++field) {
    if (!written[field]) continue;
    std::string name(base_.fieldName(field));
    if (!word(name)) writtenFields_.insert(std::move(name));
  }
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
    const std::uint32_t outer = byNameId_[base_.fromId(r)], inner = byNameId_[base_.toId(r)];
    if (parent_[inner] != kNone || above(outer, inner)) continue;
    parent_[inner] = outer;
    from.push(outer);
    to.push(inner);
  }
  std::vector<std::uint32_t> rows(n, FactBase::none());  // by id: its entity's row in the base
  for (std::uint32_t e = 0; e < base_.entities(); ++e) rows[byNameId_[base_.keyId(e)]] = e;
  for (std::uint32_t id = 0; id < n; ++id) {
    const std::uint32_t row = rows[id];
    if (row == FactBase::none() || parent_[id] != kNone || expected_.test(id)) continue;
    const std::uint32_t scope = base_.parentKeyId(row);
    if (scope >= byNameId_.size() || byNameId_[scope] == kNone || byNameId_[scope] == id) continue;
    if (base_.entityOf(base_.parentKey(row)) == FactBase::none()) continue;
    const std::uint32_t outer = byNameId_[scope];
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
  std::vector<std::uint32_t> rows(n, FactBase::none());  // by id: its entity's row in the base
  for (std::uint32_t e = 0; e < base_.entities(); ++e) rows[byNameId_[base_.keyId(e)]] = e;
  for (std::uint32_t id = 0; id < n; ++id) {
    const std::uint32_t row = rows[id];
    if (row == FactBase::none() || expected_.test(id)) continue;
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
    of.first.push(byNameId_[base_.fromId(r)]);
    of.second.push(byNameId_[base_.toId(r)]);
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
  const auto carriers = flags_.find(flag);
  if (carriers == flags_.end()) return false;
  const std::uint32_t at = idOf(&id);
  return at != kNone && carriers->second.test(at);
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
  const std::uint32_t at = idOf(&id);
  return at != kNone && entity(id) != FactBase::none() && !expected_.test(at);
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
