#ifndef DRIFTCORE_SCENE_VIEWLIST_HPP
#define DRIFTCORE_SCENE_VIEWLIST_HPP

#include <string>
#include <vector>

#include "drift/core/scene/ListFilter.hpp"
#include "drift/core/scene/ListOf.hpp"

namespace drift {
namespace core {
namespace scene {

/// A list of the reader's page as its tool declares it (REQ-01826-1): a panel of the bottom bar, a tab of a box's card or
/// a count of a closed module.
struct ViewList {
  std::string name;                 ///< how the declaration names it, for what opens it
  std::string title;                ///< what the page calls it
  std::string color;                ///< a token of the viewer's palette
  ListOf of = ListOf::Contents;     ///< what it holds
  std::vector<std::string> kinds = {};    ///< of artefacts, contracts, proofs or rules: the kinds it holds; empty, every one
  std::string note = "";            ///< a line over the list; "" for none
  std::string folded = "";          ///< the root whose rules, their file under it, fold into one line; "" for none
  std::string opens = "";           ///< a tab's or a count's: the panel it opens; "" for none
  std::vector<ListFilter> filters = {};
  bool lines = false;  ///< of rules: whether each shows its clauses before it is pressed
  bool sought = true;  ///< of a panel: whether the palette offers it, and its rules
  std::string accent = "";  ///< the colour the palette writes it in; "" for `color`
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_VIEWLIST_HPP
