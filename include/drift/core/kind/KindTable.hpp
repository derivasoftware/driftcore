#ifndef DRIFTCORE_KIND_KINDTABLE_HPP
#define DRIFTCORE_KIND_KINDTABLE_HPP

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/kind/Base.hpp"
#include "drift/core/kind/KindRow.hpp"

namespace drift {
namespace core {
namespace kind {

/// The kinds a workspace knows, each with one parent (driftcore): the core's base kinds, then each domain's, declared
/// under a base or one of their own by its qualified name and interned in the order loaded (METADOMAIN-2 §1). Mechanisms that work on kinds
/// (query's patterns, the rules) ask whether a kind is a base, so they apply to every child kind of every domain.
/// Descent is one bit test: each kind keeps its ancestors as a bit set that grows with the table, with no limit on how
/// many kinds it holds.
class KindTable {
 public:
  /// The table of entity kinds, holding the core's bases (Base).
  static KindTable entities();
  /// The table of relation kinds, holding the core's bases (BaseRelation).
  static KindTable relations();

  /// Interns a kind of qualified name `name` under `parent`, with the fields it declares of its own, and gives its
  /// place, the next one. A name already in the table, a base's included, is a std::invalid_argument, and so is a
  /// parent the table does not hold.
  KindId add(const std::string& name, KindId parent, std::vector<std::string> fields = {});
  KindId add(const std::string& name, const std::string& parent, std::vector<std::string> fields = {});

  /// The kind a name names; nothing when the table holds none of that name.
  std::optional<KindId> idOf(const std::string& name) const;
  /// Whether the table holds a kind at that place.
  bool holds(KindId kind) const { return kind < rows_.size(); }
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
  KindTable() = default;
  /// The kind's row; a place the table does not hold is a std::out_of_range.
  const KindRow& rowOf(KindId kind) const;
  KindId put(const std::string& name, std::optional<KindId> parent, std::vector<std::string> fields);

  std::vector<KindRow> rows_;
  std::map<std::string, KindId> byName_;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_KINDTABLE_HPP
