#ifndef DRIFTCORE_RULES_IWORDS_HPP
#define DRIFTCORE_RULES_IWORDS_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace rules {

/// The words of a tool's domain the rule engine reads by name (METADOMAIN-2 §1, Words; DS-1201 T4): the fields a rule
/// may read, the values a closed field may hold, and the field and value that make a rule a warning. No tool word is
/// written inside the core. Not FactWords: those are the words the facts read a fact base by (what holds what, a
/// name's field, the expected flag); these are the words the engine reads a rule by.
class IWords {
 public:
  virtual ~IWords() = default;
  /// Every field name a kind of the domain declares: a field a rule reads that none declares is unknown, with the one a
  /// single edit away when there is one (DS-801).
  virtual const std::vector<std::string>& fields() const = 0;
  /// Whether some kind of the domain declares the field, a family of fields (local.*) included: one no kind declares
  /// is read only where something writes it.
  virtual bool declares(const std::string& field) const = 0;
  /// Whether some kind declares the field a list of names, so has(x.f, v) can hold (DS-1142).
  virtual bool isList(const std::string& field) const = 0;
  /// Whether a written name has the shape the tool gives a constant's identity (an artefact's, REQ-00001-1 in ds): one
  /// that resolves to nothing declared is told, as no other written name is (DS-1201 T4-1, DS-799). No name, unless the
  /// tool writes its constants by an identity of their own. The default spares a lockstep merge while ds moves onto the
  /// core's validator (T4-1's ds side overrides it); once DS-1202 has every tool overriding it, it becomes pure again.
  virtual bool identityShaped(const std::string& written) const {
    static_cast<void>(written);
    return false;
  }
  /// The values a closed field may hold, or nullptr when it is open: a rule comparing it with another value reads what
  /// cannot be (DS-801).
  virtual const std::vector<std::string>* values(const std::string& field) const = 0;
  /// The field a rule's severity is written in, and the value that makes it a warning (DS-1146): a broken warning rule
  /// is told as RuleCode::BrokenWarning.
  virtual const std::string& severityField() const = 0;
  virtual const std::string& warningValue() const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IWORDS_HPP
