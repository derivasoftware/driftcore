#ifndef DRIFTCORE_KIND_KINDTABLE_HPP
#define DRIFTCORE_KIND_KINDTABLE_HPP

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "drift/core/kind/Base.hpp"

namespace drift {
namespace core {
namespace kind {

/// The kinds a workspace knows, each with one parent (driftcore): the core's base kinds, then each domain's, declared
/// under a base or one of their own, each with the stable id its domain gives it. Mechanisms that work on kinds
/// (query's patterns, the rules) ask whether a kind is a base, so they apply to every child kind of every domain.
/// Descent is one bit test: each kind keeps its ancestors as a bit set that grows with the table, with no limit on how
/// many kinds it holds.
class KindTable {
 public:
  /// The table of entity kinds, holding the core's bases (Base).
  static KindTable entities();
  /// The table of relation kinds, holding the core's bases (BaseRelation).
  static KindTable relations();

  /// Adds a kind of id `id` (a domain's number and its own index, kindId) under `parent`, with the fields it declares
  /// of its own. An id or a name already in the table, a base's included, is a std::invalid_argument, and so is a
  /// parent the table does not hold, and a kind of domain 0 (the core's).
  KindId add(KindId id, const std::string& name, KindId parent, std::vector<std::string> fields = {});
  KindId add(KindId id, const std::string& name, const std::string& parent, std::vector<std::string> fields = {});

  /// The kind a name names; nothing when the table holds none of that name.
  std::optional<KindId> idOf(const std::string& name) const;
  /// Whether the table holds a kind of that id.
  bool holds(KindId kind) const { return slot_.count(kind) != 0; }
  const std::string& nameOf(KindId kind) const;
  /// The kind's parent; nothing for the root.
  std::optional<KindId> parentOf(KindId kind) const;
  /// Whether `kind` is `base` or descends from it: one bit of the kind's ancestors.
  bool isA(KindId kind, KindId base) const;
  bool isA(KindId kind, Base base) const { return isA(kind, id(base)); }
  bool isA(KindId kind, BaseRelation base) const { return isA(kind, id(base)); }
  /// The kind and each of its ancestors, the kind first and the root last.
  std::vector<KindId> lineOf(KindId kind) const;
  /// Every kind that is-a `base`, `base` included, in the order they were added.
  std::vector<KindId> descendantsOf(KindId base) const;
  /// Whether the kind declares the field, itself or through an ancestor.
  bool declares(KindId kind, const std::string& field) const;
  std::size_t size() const { return rows_.size(); }

 private:
  struct Row {
    KindId id;
    std::string name;
    std::optional<KindId> parent;
    std::vector<std::string> fields;
    std::vector<std::uint64_t> ancestors;  ///< a bit per slot of the table: the kind itself and every ancestor
  };
  KindTable() = default;
  /// The table's own place for a kind (the order it was added in): what the ancestors' bits are numbered by.
  std::size_t slotOf(KindId kind) const;
  void put(KindId id, const std::string& name, std::optional<KindId> parent, std::vector<std::string> fields);

  std::vector<Row> rows_;
  std::unordered_map<KindId, std::size_t> slot_;
  std::map<std::string, KindId> byName_;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_KINDTABLE_HPP
