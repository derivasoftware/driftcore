#ifndef DRIFTCORE_RULES_CHECKS_HPP
#define DRIFTCORE_RULES_CHECKS_HPP

#include <array>
#include <cstddef>
#include <string>
#include <utility>

#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeRow.hpp"
#include "drift/core/finding/Finding.hpp"
#include "drift/core/finding/Location.hpp"
#include "drift/core/rules/RuleCode.hpp"

namespace drift {
namespace core {
namespace rules {

/// A domain's checks lent to the rule engine (METADOMAIN-2 §1, Checks; DS-1201 T4): its own catalogue, and for each
/// place that tells a finding (RuleCode) the code of that catalogue it tells. A finding carries the tool's code,
/// severity, meaning and fix, and costs a lookup by index; the engine is templated on Code, so no virtual call.
template <class Code, class Row = drift::core::finding::CodeRow<Code>>
class Checks {
 public:
  Checks(const drift::core::finding::Catalogue<Code, Row>& catalogue, std::array<Code, kRuleCodes> codes)
      : catalogue_(catalogue), codes_(codes) {}
  /// The code of the domain's catalogue that a place tells.
  Code codeOf(RuleCode place) const { return codes_[static_cast<std::size_t>(place)]; }
  /// The finding a place tells, made by the domain's catalogue.
  drift::core::finding::Finding finding(RuleCode place, std::string message, drift::core::finding::Location at,
                                        std::string subject) const {
    return catalogue_.finding(codeOf(place), std::move(message), std::move(at), std::move(subject));
  }

 private:
  const drift::core::finding::Catalogue<Code, Row>& catalogue_;
  std::array<Code, kRuleCodes> codes_;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_CHECKS_HPP
