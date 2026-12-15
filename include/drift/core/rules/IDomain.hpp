#ifndef DRIFTCORE_RULES_IDOMAIN_HPP
#define DRIFTCORE_RULES_IDOMAIN_HPP

#include <string>

#include "drift/core/rules/IKinds.hpp"
#include "drift/core/rules/IRelations.hpp"
#include "drift/core/rules/IWords.hpp"

namespace drift {
namespace core {
namespace rules {

/// A tool's domain as the rule engine reads it (METADOMAIN-2 §1; DS-1201 T4): its kinds, its relations, its words, and
/// whether a name lies in a part of the workspace not read, so a name inside a spec the check did not read is not told
/// unknown (DS-948). Asked per formula while validating and resolving, never inside a solve. DS-1203 generates it from
/// the tool's .dd; until then a tool writes it by hand.
class IDomain : public IKinds, public IRelations, public IWords {
 public:
  /// Whether a name lies in a spec the check did not read (DS-948). Its one home: the engine asks the domain, never
  /// the facts (code-f3, w2:p2N, 2026-12-15).
  virtual bool intoUnread(const std::string& name) const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IDOMAIN_HPP
