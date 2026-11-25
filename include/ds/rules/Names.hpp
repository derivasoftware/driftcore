#ifndef DRIFTSPEC_RULES_NAMES_HPP
#define DRIFTSPEC_RULES_NAMES_HPP

#include <string>

namespace ds {
namespace rules {

/// How a domain resolves a name written in a scope to an identity (driftcore): its own scoping rules. The rule engine
/// asks it for every entity and definition a formula names.
class INames {
 public:
  virtual ~INames() = default;
  /// The identity `name` means as written inside `scope`; "" when it means nothing.
  virtual std::string resolve(const std::string& name, const std::string& scope) const = 0;
};

}  // namespace rules
}  // namespace ds

#endif  // DRIFTSPEC_RULES_NAMES_HPP
