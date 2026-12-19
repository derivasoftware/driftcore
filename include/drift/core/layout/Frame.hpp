#ifndef DRIFTCORE_LAYOUT_FRAME_HPP
#define DRIFTCORE_LAYOUT_FRAME_HPP

#include <string>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace layout {

/// A box to pack (DS-389): its identity, how its children are arranged and their frames. It is all the packer is
/// given: what the box stands for stays with the projection that made it.
struct Frame {
  /// How the children of a box are arranged.
  enum class Arrangement {
    Fixed,    ///< the box has its size and each child sits where it is told
    Shelves,  ///< the children fill shelves left to right, no wider than a target, with room around them
    Tree,     ///< the first child is centred over the row of the others, with room between them for a trunk
    Layered,  ///< the children are layered along the edges between them, as a container of a drawing (DS-392)
    Lane,     ///< a column of its parent: the kids of all its parent's lanes are layered together, each in its own (DS-664)
    Column,   ///< the children one under another, each on a shelf of its own, with room around them as shelves (DS-1334)
  };

  std::string id;                                ///< what the box is known by, to whoever reads where it lands
  Arrangement arrangement = Arrangement::Fixed;  ///< how its children are arranged
  std::vector<Frame> kids;                       ///< its children, in the order they are arranged
  double w = 0;                                  ///< Fixed: its width
  double h = 0;                                  ///< Fixed: its height
  std::vector<std::pair<double, double>> at;     ///< Fixed: where each child sits, from the top left corner
  double gap = 0;                                ///< Shelves, Column: between children and shelves; Tree: in the row
  double atLeast = 0;                            ///< Shelves: the target is never narrower
  double factor = 1;                             ///< Shelves: the target is the side of the children's area by it
  double left = 0;                               ///< Shelves, Column: the room left of the shelves
  double top = 0;                                ///< Shelves, Column: the room above them
  double right = 0;                              ///< Shelves, Column: the room right of them
  double bottom = 0;                             ///< Shelves, Column: the room below them
  std::vector<Frame> ports;                      ///< Shelves, Column: boxes on the left border, half outside
  double portTop = 0;                            ///< Shelves, Column: where the first port sits
  double portGap = 0;                            ///< Shelves, Column: between ports
  double drop = 0;                               ///< Tree: between the first child and the row
  double label = 0;                              ///< Layered, Lane: the width its label takes
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_FRAME_HPP
