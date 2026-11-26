#ifndef DRIFTSPEC_THEME_KINDBADGE_HPP
#define DRIFTSPEC_THEME_KINDBADGE_HPP

#include <string>

namespace ds {
namespace theme {

/// A kind's badge in a terminal, as the language's Palette says (driftcore L8): its SGR parameter ("" for the
/// terminal's own colour).
struct KindBadge {
  std::string kind;  ///< the classifier the IR names; "" for a box that names none
  std::string sgr;
};

}  // namespace theme
}  // namespace ds

#endif  // DRIFTSPEC_THEME_KINDBADGE_HPP
