#ifndef DRIFTCORE_KIND_KINDTABLE_HPP
#define DRIFTCORE_KIND_KINDTABLE_HPP

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/kind/Base.hpp"
#include "drift/core/kind/KindRow.hpp"
#include "drift/core/kind/Trait.hpp"

namespace drift {
namespace core {
namespace kind {

/// The kinds a workspace knows, each with one parent (driftcore): the core's bases (CoreBases), then each domain's,
/// declared under a base or one of their own by its qualified name `domain:kind` and interned in the order loaded
/// (METADOMAIN-2 §1). Mechanisms that work on kinds (query's patterns, the rules) ask whether a kind is-a base or has a
/// trait, so they apply to every child kind of every domain. Descent is one bit test: each kind keeps its ancestors as
/// a bit set that grows with the table, with no limit on how many kinds it holds.
class KindTable {
 public:
  /// The table of entity kinds, holding the core's entity bases and its traits.
  static KindTable entities();
  /// The table of relation kinds, holding the core's relation bases.
  static KindTable relations();

  /// Interns a kind named `domain:kind` under `parent`, with the fields and traits it declares of its own, and gives
  /// its place, the next one. A name not written `domain:kind`, a name already in the table, a parent the table does
  /// not hold and a trait it does not know are each a std::invalid_argument naming it.
  KindId add(const std::string& name, KindId parent, std::vector<std::string> fields = {},
             std::vector<std::string> traits = {});
  KindId add(const std::string& name, const std::string& parent, std::vector<std::string> fields = {},
             std::vector<std::string> traits = {});

  /// The kind a name names; nothing when the table holds none of that name.
  std::optional<KindId> idOf(const std::string& name) const;
  /// Whether the table holds a kind at that place.
  bool holds(KindId kind) const { return kind < rows_.size(); }
  const std::string& nameOf(KindId kind) const;
  /// The kind's parent; nothing for a base.
  std::optional<KindId> parentOf(KindId kind) const;
  /// Whether `kind` is `base` or descends from it: one bit of the kind's ancestors.
  bool isA(KindId kind, KindId base) const;
  /// The kind and each of its ancestors, the kind first and its base last.
  std::vector<KindId> lineOf(KindId kind) const;
  /// Every kind that is-a `base`, `base` included, in the order they were added.
  std::vector<KindId> descendantsOf(KindId base) const;
  /// Whether the kind declares the field, itself, through a trait or through an ancestor.
  bool declares(KindId kind, const std::string& field) const;
  /// Whether the kind carries the trait, itself or through an ancestor.
  bool has(KindId kind, const std::string& trait) const;
  std::size_t size() const { return rows_.size(); }

 private:
  KindTable() = default;
  /// The kind's row; a place the table does not hold is a std::out_of_range.
  const KindRow& rowOf(KindId kind) const;
  KindId put(const std::string& name, std::optional<KindId> parent, std::vector<std::string> fields,
             std::vector<std::string> traits);
  /// Interns the core's bases, each under its parent ("" for a root), in the order written.
  void putBases(const std::vector<Base>& bases);
  /// Whether a name is written `domain:kind`: one colon, a name on each side, no space (METADOMAIN-2 §1). The core's
  /// bases are the only bare names, and only the table interns them.
  static bool qualified(const std::string& name);

  std::vector<KindRow> rows_;
  std::map<std::string, KindId> byName_;
  std::map<std::string, std::vector<std::string>> traits_;  ///< the traits the table knows, with their fields
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_KINDTABLE_HPP
