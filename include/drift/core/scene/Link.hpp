#ifndef DRIFTCORE_SCENE_LINK_HPP
#define DRIFTCORE_SCENE_LINK_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// A relation between two nodes of the scene, of one kind, with what produces it: the
/// members that call (calls), the attribute that owns or refers (owns, shares, refs), the
/// sequences where a call is written. A viewer lifts it to the boxes it can see.
struct Link {
  std::string from;                    ///< a node: the member row or the unit the relation starts at
  std::string to;                      ///< a node: the member row, unit or interface it reaches
  std::string kind;                    ///< inherits, realises, owns, shares, refs, uses or calls
  int count = 0;                       ///< how many times the model states it
  std::string multiplicity;            ///< owns, shares, refs: 1, 0..1 or *
  std::vector<std::string> sequences;  ///< calls: the sequences that write the call
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LINK_HPP
