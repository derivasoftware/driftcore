#ifndef DRIFTCORE_RULES_IRELATIONS_HPP
#define DRIFTCORE_RULES_IRELATIONS_HPP

#include <string>

namespace drift {
namespace core {
namespace rules {

/// The relations of a tool's domain, by name, with the kinds each may join (METADOMAIN-2 §1, Relations; DS-1201 T4).
class IRelations {
 public:
  virtual ~IRelations() = default;
  /// Whether a rule may name the relation.
  virtual bool isRelation(const std::string& name) const = 0;
  /// Whether the relation may leave (`from`) or reach an entity of the kind, true when the domain says nothing: a
  /// relation that never can is W-RULE-NEVER-MATCHES. `kind` is the entity's own kind name, and the domain answers by
  /// descent, so a relation declared on a base joins its descendants; the engine never compares kind names itself.
  virtual bool joins(const std::string& relation, const std::string& kind, bool from) const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IRELATIONS_HPP
