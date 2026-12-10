#ifndef DRIFTCORE_FACTS_PERSPECTIVE_HPP
#define DRIFTCORE_FACTS_PERSPECTIVE_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace facts {

/// What a kind is part of (DS-1035): a delta compares each perspective with its own matcher.
enum class Perspective : std::uint8_t {
  Static,   ///< what the model is made of: boxes, members, artefacts
  Dynamic,  ///< what it does: behaviours and their steps
  Logic,    ///< what judges it: rules, checks, definitions
  View,     ///< what shows it: diagrams, walkthroughs
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_PERSPECTIVE_HPP
