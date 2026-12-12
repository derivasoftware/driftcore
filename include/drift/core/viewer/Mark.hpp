#ifndef DRIFTCORE_VIEWER_MARK_HPP
#define DRIFTCORE_VIEWER_MARK_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace viewer {

/// What a change did to one entity, as the viewer marks it (DS-1081): added, changed, moved, renamed, revised, merged
/// or removed; its kind and perspective, its parent and name (a removed one's from the version before, for its ghost),
/// the content fields that changed, the keys it was before (a rename, a revision or a merge), the ladder's rule and
/// whether the pair waits for a person.
struct Mark {
  std::string key;
  std::string mark;
  std::string kind;
  std::string perspective;
  std::string parent;
  std::string name;
  std::vector<std::string> fields;
  std::vector<std::string> was;
  std::string rule;
  bool proposed = false;
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_MARK_HPP
