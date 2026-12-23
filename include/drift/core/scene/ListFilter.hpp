#ifndef DRIFTCORE_SCENE_LISTFILTER_HPP
#define DRIFTCORE_SCENE_LISTFILTER_HPP

#include <string>

#include "drift/core/scene/ListKeep.hpp"

namespace drift {
namespace core {
namespace scene {

/// A filter over a list of the reader's page, as its tool calls it (REQ-01826-1).
struct ListFilter {
  std::string title;
  ListKeep keep = ListKeep::All;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LISTFILTER_HPP
