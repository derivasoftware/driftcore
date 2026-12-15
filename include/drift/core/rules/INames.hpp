#ifndef DRIFTCORE_RULES_INAMES_HPP
#define DRIFTCORE_RULES_INAMES_HPP

#include <string>

namespace drift {
namespace core {
namespace rules {

/// How a written name resolves in a scope, as the tool resolves it (DS-1201 T4; the parked da2c2fa's INames).
class INames {
 public:
  virtual ~INames() = default;
  /// The identity the name reaches from the scope; "" when it reaches none.
  virtual std::string resolve(const std::string& name, const std::string& scope) const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_INAMES_HPP
