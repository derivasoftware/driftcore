#ifndef DRIFTSPEC_KIND_KINDTABLE_HPP
#define DRIFTSPEC_KIND_KINDTABLE_HPP

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "ds/kind/Base.hpp"

namespace ds {
namespace kind {

/// The kinds a workspace knows, each with one parent (driftcore): the core's base kinds first, then each domain's,
/// declared as children of a base or of one another. Mechanisms that work on kinds (query's patterns, the rules)
/// ask whether a kind is a base, so they apply to every child kind of every domain.
class KindTable {
 public:
  /// The table of entity kinds, holding the core's bases (Base), in their order.
  static KindTable entities();
  /// The table of relation kinds, holding the core's bases (BaseRelation), in their order.
  static KindTable relations();

  /// Adds a kind under `parent`, with the fields it declares of its own; its id. A name already in the table, a base's
  /// included, is a std::invalid_argument, and so is a parent the table does not hold.
  KindId add(const std::string& name, KindId parent, std::vector<std::string> fields = {});
  KindId add(const std::string& name, const std::string& parent, std::vector<std::string> fields = {});

  /// The kind a name names; nothing when the table holds none of that name.
  std::optional<KindId> idOf(const std::string& name) const;
  const std::string& nameOf(KindId kind) const;
  /// The kind's parent; nothing for the root.
  std::optional<KindId> parentOf(KindId kind) const;
  /// Whether `kind` is `base` or descends from it.
  bool isA(KindId kind, KindId base) const;
  bool isA(KindId kind, Base base) const { return isA(kind, static_cast<KindId>(base)); }
  bool isA(KindId kind, BaseRelation base) const { return isA(kind, static_cast<KindId>(base)); }
  /// The kind and each of its ancestors, the kind first and the root last.
  std::vector<KindId> lineOf(KindId kind) const;
  /// Every kind that is-a `base`, `base` included, in the order they were added.
  std::vector<KindId> descendantsOf(KindId base) const;
  /// Whether the kind declares the field, itself or through an ancestor.
  bool declares(KindId kind, const std::string& field) const;
  /// How many kinds the table holds.
  std::size_t size() const { return kinds_.size(); }

 private:
  struct Row {
    std::string name;
    std::optional<KindId> parent;
    std::vector<std::string> fields;
  };
  KindTable() = default;
  const Row& rowOf(KindId kind) const;

  std::vector<Row> kinds_;
  std::map<std::string, KindId> byName_;
};

}  // namespace kind
}  // namespace ds

#endif  // DRIFTSPEC_KIND_KINDTABLE_HPP
