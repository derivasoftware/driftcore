#ifndef DRIFTCORE_LAYOUT_BAND_HPP
#define DRIFTCORE_LAYOUT_BAND_HPP

namespace drift {
namespace core {
namespace layout {

/// The gap under a node's layer (DS-392): the band its outgoing jogs live in.
struct Band {
  int top = 0;
  int bottom = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_BAND_HPP
