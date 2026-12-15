#ifndef DRIFTCORE_RULES_IKINDS_HPP
#define DRIFTCORE_RULES_IKINDS_HPP

#include <string>

namespace drift {
namespace core {
namespace rules {

/// The kinds of a tool's domain, as the rule engine asks of them by the names a rule writes (METADOMAIN-2 §1, Kinds;
/// DS-1201 T4). The engine names no kind of any tool. A domain on the core's kind table answers by descent, so a base
/// written in a rule covers every kind under it.
class IKinds {
 public:
  virtual ~IKinds() = default;
  /// Whether a word a rule writes in `for <kind> x` or `x is <kind>` is a kind of the domain.
  virtual bool isKind(const std::string& name) const = 0;
  /// Whether a name written in a formula and declared as an entity of this kind is that entity wherever it stands,
  /// after = and != too (DS-799): a kind with the lifecycle trait, which was the artefact base.
  virtual bool isConstantKind(const std::string& kind) const = 0;
  /// Whether a name of an entity of this kind, written once in a formula, is that entity rather than a variable
  /// (DS-799): a package's, in DriftSpec.
  virtual bool isNamespaceKind(const std::string& kind) const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IKINDS_HPP
