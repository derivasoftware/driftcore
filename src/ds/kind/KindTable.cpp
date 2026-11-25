#include "ds/kind/KindTable.hpp"

#include <stdexcept>
#include <utility>

namespace ds {
namespace kind {

KindTable KindTable::entities() {
  KindTable t;
  t.kinds_.push_back({"entity", std::nullopt, {}});
  t.byName_["entity"] = 0;
  const auto e = static_cast<KindId>(Base::Entity);
  const auto structure = t.add("structure", e);
  t.add("container", structure);
  t.add("classifier", structure);
  const auto feature = t.add("feature", structure);
  t.add("property", feature);
  t.add("operation", feature);
  t.add("artefact", e, {"status", "revision", "text"});
  const auto behaviour = t.add("behaviour", e);
  t.add("step", behaviour);
  t.add("logic", e);
  t.add("view", e, {"include", "exclude", "depth"});
  return t;
}

KindTable KindTable::relations() {
  KindTable t;
  t.kinds_.push_back({"relation", std::nullopt, {}});
  t.byName_["relation"] = 0;
  t.add("contains", 0);
  t.add("depends", 0);
  t.add("traces", 0);
  return t;
}

KindId KindTable::add(const std::string& name, KindId parent, std::vector<std::string> fields) {
  if (parent >= kinds_.size()) throw std::invalid_argument("no kind of id " + std::to_string(parent) + " to be the parent of " + name);
  if (byName_.count(name)) throw std::invalid_argument("the kind " + name + " is already declared");
  const auto id = static_cast<KindId>(kinds_.size());
  kinds_.push_back({name, parent, std::move(fields)});
  byName_[name] = id;
  return id;
}

KindId KindTable::add(const std::string& name, const std::string& parent, std::vector<std::string> fields) {
  const auto p = idOf(parent);
  if (!p) throw std::invalid_argument("no kind " + parent + " to be the parent of " + name);
  return add(name, *p, std::move(fields));
}

std::optional<KindId> KindTable::idOf(const std::string& name) const {
  const auto it = byName_.find(name);
  if (it == byName_.end()) return std::nullopt;
  return it->second;
}

const KindTable::Row& KindTable::rowOf(KindId kind) const {
  if (kind >= kinds_.size()) throw std::out_of_range("no kind of id " + std::to_string(kind));
  return kinds_[kind];
}

const std::string& KindTable::nameOf(KindId kind) const { return rowOf(kind).name; }

std::optional<KindId> KindTable::parentOf(KindId kind) const { return rowOf(kind).parent; }

bool KindTable::isA(KindId kind, KindId base) const {
  // one parent each and a shallow tree: walking up is a handful of steps
  for (std::optional<KindId> k = kind; k; k = rowOf(*k).parent)
    if (*k == base) return true;
  return false;
}

std::vector<KindId> KindTable::lineOf(KindId kind) const {
  std::vector<KindId> out;
  for (std::optional<KindId> k = kind; k; k = rowOf(*k).parent) out.push_back(*k);
  return out;
}

std::vector<KindId> KindTable::descendantsOf(KindId base) const {
  std::vector<KindId> out;
  for (KindId k = 0; k < kinds_.size(); ++k)
    if (isA(k, base)) out.push_back(k);
  return out;
}

bool KindTable::declares(KindId kind, const std::string& field) const {
  for (const KindId k : lineOf(kind))
    for (const auto& f : rowOf(k).fields)
      if (f == field) return true;
  return false;
}

}  // namespace kind
}  // namespace ds
