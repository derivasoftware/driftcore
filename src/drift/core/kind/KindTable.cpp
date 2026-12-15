#include "drift/core/kind/KindTable.hpp"

#include <stdexcept>
#include <utility>

#include "drift/core/kind/CoreBases.hpp"

namespace drift {
namespace core {
namespace kind {

KindTable KindTable::entities() {
  KindTable t;
  for (const Trait& trait : coreTraits()) t.traits_[trait.name] = trait.fields;
  t.putBases(entityBases());
  return t;
}

KindTable KindTable::relations() {
  KindTable t;
  t.putBases(relationBases());
  return t;
}

void KindTable::putBases(const std::vector<Base>& bases) {
  for (const Base& base : bases)
    put(base.name, base.parent.empty() ? std::nullopt : idOf(base.parent), base.fields, {});
}

bool KindTable::qualified(const std::string& name) {
  const auto colon = name.find(':');
  return colon != std::string::npos && colon > 0 && colon + 1 < name.size() &&
         name.find(':', colon + 1) == std::string::npos && name.find_first_of(" \t\n") == std::string::npos;
}

KindId KindTable::put(const std::string& name, std::optional<KindId> parent, std::vector<std::string> fields,
                      std::vector<std::string> traits) {
  if (byName_.count(name)) throw std::invalid_argument("the kind " + name + " is already declared");
  for (const auto& trait : traits)
    if (!traits_.count(trait)) throw std::invalid_argument("no trait " + trait + " for the kind " + name);
  const KindId kind = static_cast<KindId>(rows_.size());
  std::vector<std::uint64_t> ancestors = parent ? rowOf(*parent).ancestors : std::vector<std::uint64_t>{};
  ancestors.resize(kind / 64 + 1, 0);  // the set grows with the table: no limit on how many kinds it holds
  ancestors[kind / 64] |= std::uint64_t{1} << (kind % 64);
  rows_.push_back({kind, name, parent, std::move(fields), std::move(ancestors), std::move(traits)});
  byName_[name] = kind;
  return kind;
}

KindId KindTable::add(const std::string& name, KindId parent, std::vector<std::string> fields,
                      std::vector<std::string> traits) {
  if (!qualified(name)) throw std::invalid_argument("the kind " + name + " is not written domain:kind");
  if (!holds(parent)) throw std::invalid_argument("no kind at place " + std::to_string(parent) + " to be the parent of " + name);
  return put(name, parent, std::move(fields), std::move(traits));
}

KindId KindTable::add(const std::string& name, const std::string& parent, std::vector<std::string> fields,
                      std::vector<std::string> traits) {
  if (!qualified(name)) throw std::invalid_argument("the kind " + name + " is not written domain:kind");
  const auto p = idOf(parent);
  if (!p) throw std::invalid_argument("no kind " + parent + " to be the parent of " + name);
  return add(name, *p, std::move(fields), std::move(traits));
}

std::optional<KindId> KindTable::idOf(const std::string& name) const {
  const auto it = byName_.find(name);
  if (it == byName_.end()) return std::nullopt;
  return it->second;
}

const KindRow& KindTable::rowOf(KindId kind) const {
  if (!holds(kind)) throw std::out_of_range("no kind at place " + std::to_string(kind));
  return rows_[kind];
}

const std::string& KindTable::nameOf(KindId kind) const { return rowOf(kind).name; }

std::optional<KindId> KindTable::parentOf(KindId kind) const { return rowOf(kind).parent; }

bool KindTable::isA(KindId kind, KindId base) const {
  if (!holds(kind) || !holds(base)) return false;
  const auto& bits = rows_[kind].ancestors;
  const std::size_t word = base / 64;
  return word < bits.size() && ((bits[word] >> (base % 64)) & 1u) != 0;
}

std::vector<KindId> KindTable::lineOf(KindId kind) const {
  std::vector<KindId> out;
  for (std::optional<KindId> k = kind; k; k = rowOf(*k).parent) out.push_back(*k);
  return out;
}

std::vector<KindId> KindTable::descendantsOf(KindId base) const {
  std::vector<KindId> out;
  for (const KindRow& r : rows_)
    if (isA(r.id, base)) out.push_back(r.id);
  return out;
}

bool KindTable::declares(KindId kind, const std::string& field) const {
  for (const KindId k : lineOf(kind)) {
    const KindRow& row = rowOf(k);
    for (const auto& f : row.fields)
      if (f == field) return true;
    for (const auto& trait : row.traits)
      for (const auto& f : traits_.at(trait))
        if (f == field) return true;
  }
  return false;
}

bool KindTable::has(KindId kind, const std::string& trait) const {
  for (const KindId k : lineOf(kind))
    for (const auto& t : rowOf(k).traits)
      if (t == trait) return true;
  return false;
}

}  // namespace kind
}  // namespace core
}  // namespace drift
