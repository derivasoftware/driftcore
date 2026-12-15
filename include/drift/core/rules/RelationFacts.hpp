#ifndef DRIFTCORE_RULES_RELATIONFACTS_HPP
#define DRIFTCORE_RULES_RELATIONFACTS_HPP

#include "drift/core/memory/Csr.hpp"

namespace drift {
namespace core {
namespace rules {

/// One relation both ways, as a Csr over ids: each source's targets in the order stated, and each target's sources.
struct RelationFacts {
  drift::core::memory::Csr forward;
  drift::core::memory::Csr backward;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_RELATIONFACTS_HPP
