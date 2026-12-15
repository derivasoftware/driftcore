#ifndef DRIFTCORE_RULES_KINDFACTS_HPP
#define DRIFTCORE_RULES_KINDFACTS_HPP

#include <string>
#include <vector>

#include "drift/core/memory/Bitset.hpp"

namespace drift {
namespace core {
namespace rules {

/// The declared entities of one kind, and of every kind under it when it is a base: in the order of their names, and
/// as a bit by id.
struct KindFacts {
  std::vector<const std::string*> members;
  drift::core::memory::Bitset bits;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_KINDFACTS_HPP
