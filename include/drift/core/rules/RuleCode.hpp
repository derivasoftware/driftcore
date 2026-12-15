#ifndef DRIFTCORE_RULES_RULECODE_HPP
#define DRIFTCORE_RULES_RULECODE_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace rules {

/// The places in the rule engine that tell a finding (DS-1201 T4). Not codes: a domain's checks are generated from
/// it (METADOMAIN-2 §1, Checks), and it says which of its checks each place tells (Checks). The comments name, as an
/// example, the check DriftSpec lends for each; the engine names none.
enum class RuleCode : std::size_t {
  Unknown,        ///< E-RULE-UNKNOWN: a kind, relation, field or name the domain does not have
  Arity,          ///< E-RULE-ARITY: a definition applied to the wrong number of terms
  Unsafe,         ///< E-RULE-UNSAFE: a variable nothing binds
  Unstratified,   ///< E-RULE-UNSTRATIFIED: a definition that negates itself through recursion
  Pattern,        ///< E-RULE-PATTERN: a pattern that is no string or does not compile
  Reserved,       ///< E-RULE-RESERVED: a word the language keeps for itself
  Broken,         ///< E-RULE-BROKEN: a rule the model breaks
  BrokenWarning,  ///< W-RULE-BROKEN: a warning rule the model breaks (DS-1146)
  NeverMatches,   ///< W-RULE-NEVER-MATCHES: a relation that can never join the kind
};

/// How many places tell a finding: the size of the domain's Checks.
constexpr std::size_t kRuleCodes = 9;
static_assert(kRuleCodes == static_cast<std::size_t>(RuleCode::NeverMatches) + 1,
              "kRuleCodes counts every place: a place added after NeverMatches moves the count");

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_RULECODE_HPP
