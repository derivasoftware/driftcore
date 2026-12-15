#include "drift/core/kind/KindTable.hpp"

#include <stdexcept>
#include <utility>

namespace drift {
namespace core {
namespace kind {

namespace {
std::string idText(KindId id) { return std::to_string(domainOf(id)) + ":" + std::to_string(indexOf(id)); }
}  // namespace

KindTable KindTable::entities() {
  KindTable t;
  t.put(id(Base::Entity), "entity", std::nullopt, {});
  t.put(id(Base::Structure), "structure", id(Base::Entity), {});
  t.put(id(Base::Container), "container", id(Base::Structure), {});
  t.put(id(Base::Classifier), "classifier", id(Base::Structure), {});
  t.put(id(Base::Feature), "feature", id(Base::Structure), {});
  t.put(id(Base::Property), "property", id(Base::Feature), {});
  t.put(id(Base::Operation), "operation", id(Base::Feature), {});
  t.put(id(Base::Artefact), "artefact", id(Base::Entity), {"status", "revision", "text"});
  t.put(id(Base::Behaviour), "behaviour", id(Base::Entity), {});
  t.put(id(Base::Step), "step", id(Base::Behaviour), {});
  t.put(id(Base::Logic), "logic", id(Base::Entity), {});
  t.put(id(Base::View), "view", id(Base::Entity), {"include", "exclude", "depth"});
  return t;
}

KindTable KindTable::relations() {
  KindTable t;
  t.put(id(BaseRelation::Relation), "relation", std::nullopt, {});
  t.put(id(BaseRelation::Contains), "contains", id(BaseRelation::Relation), {});
  t.put(id(BaseRelation::Depends), "depends", id(BaseRelation::Relation), {});
  t.put(id(BaseRelation::Traces), "traces", id(BaseRelation::Relation), {});
  return t;
}

void KindTable::put(KindId kind, const std::string& name, std::optional<KindId> parent, std::vector<std::string> fields) {
  if (slot_.count(kind)) throw std::invalid_argument("the kind id " + idText(kind) + " is already declared (" + nameOf(kind) + ")");
  if (byName_.count(name)) throw std::invalid_argument("the kind " + name + " is already declared");
  const std::size_t slot = rows_.size();
  std::vector<std::uint64_t> ancestors = parent ? rows_[slotOf(*parent)].ancestors : std::vector<std::uint64_t>{};
  ancestors.resize(slot / 64 + 1, 0);  // the set grows with the table: no limit on how many kinds it holds
  ancestors[slot / 64] |= std::uint64_t{1} << (slot % 64);
  rows_.push_back({kind, name, parent, std::move(fields), std::move(ancestors)});
  slot_[kind] = slot;
  byName_[name] = kind;
}

KindId KindTable::add(KindId kind, const std::string& name, KindId parent, std::vector<std::string> fields) {
  if (domainOf(kind) == kCore) throw std::invalid_argument("the kind " + name + " takes an id of domain 0, the core's");
  if (!slot_.count(parent)) throw std::invalid_argument("no kind of id " + idText(parent) + " to be the parent of " + name);
  put(kind, name, parent, std::move(fields));
  return kind;
}

KindId KindTable::add(KindId kind, const std::string& name, const std::string& parent, std::vector<std::string> fields) {
  const auto p = idOf(parent);
  if (!p) throw std::invalid_argument("no kind " + parent + " to be the parent of " + name);
  return add(kind, name, *p, std::move(fields));
}

std::optional<KindId> KindTable::idOf(const std::string& name) const {
  const auto it = byName_.find(name);
  if (it == byName_.end()) return std::nullopt;
  return it->second;
}

std::size_t KindTable::slotOf(KindId kind) const {
  const auto it = slot_.find(kind);
  if (it == slot_.end()) throw std::out_of_range("no kind of id " + idText(kind));
  return it->second;
}

const std::string& KindTable::nameOf(KindId kind) const { return rows_[slotOf(kind)].name; }

std::optional<KindId> KindTable::parentOf(KindId kind) const { return rows_[slotOf(kind)].parent; }

bool KindTable::isA(KindId kind, KindId base) const {
  const auto k = slot_.find(kind);
  const auto b = slot_.find(base);
  if (k == slot_.end() || b == slot_.end()) return false;
  const auto& bits = rows_[k->second].ancestors;
  const std::size_t word = b->second / 64;
  return word < bits.size() && ((bits[word] >> (b->second % 64)) & 1u) != 0;
}

std::vector<KindId> KindTable::lineOf(KindId kind) const {
  std::vector<KindId> out;
  for (std::optional<KindId> k = kind; k; k = rows_[slotOf(*k)].parent) out.push_back(*k);
  return out;
}

std::vector<KindId> KindTable::descendantsOf(KindId base) const {
  std::vector<KindId> out;
  for (const Row& r : rows_)
    if (isA(r.id, base)) out.push_back(r.id);
  return out;
}

bool KindTable::declares(KindId kind, const std::string& field) const {
  for (const KindId k : lineOf(kind))
    for (const auto& f : rows_[slotOf(k)].fields)
      if (f == field) return true;
  return false;
}

}  // namespace kind
}  // namespace core
}  // namespace drift
