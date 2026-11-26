#ifndef DRIFTSPEC_THEME_PALETTE_HPP
#define DRIFTSPEC_THEME_PALETTE_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "ds/theme/KindBadge.hpp"
#include "ds/theme/Token.hpp"

namespace ds {
namespace theme {

/// What a language brings to the theme (driftcore, LEAKS L8): its tokens and its pages' tokens, the stylesheet every
/// drawing carries (where each value goes, as {{name}} and {{name:dark}}; the theme puts the values in), and the colour
/// of each kind's badge in a terminal. The theme keeps the mechanism: the filling, the font and its measures, and the
/// terminal's roles. plain() is a palette that names no language's kind: neutral tokens and a stylesheet with no rule
/// by kind.
class Palette {
 public:
  using Badge = KindBadge;


  Palette(std::vector<Token> tokens, std::map<std::string, std::vector<Token>> pages, std::string drawingStyleSheet,
          std::vector<KindBadge> badges, std::string abstractBadge, std::set<std::string> abstractKinds);
  /// A palette that names no language's kind.
  static Palette plain();

  const std::vector<Token>& tokens() const { return tokens_; }
  const std::map<std::string, std::vector<Token>>& pages() const { return pages_; }
  const std::string& drawingStyleSheet() const { return drawingStyleSheet_; }
  const std::vector<KindBadge>& badges() const { return badges_; }
  /// The badge colour of an abstract box of one of abstractKinds().
  const std::string& abstractBadge() const { return abstractBadge_; }
  const std::set<std::string>& abstractKinds() const { return abstractKinds_; }

 private:
  std::vector<Token> tokens_;
  std::map<std::string, std::vector<Token>> pages_;
  std::string drawingStyleSheet_;
  std::vector<KindBadge> badges_;
  std::string abstractBadge_;
  std::set<std::string> abstractKinds_;
};

}  // namespace theme
}  // namespace ds

#endif  // DRIFTSPEC_THEME_PALETTE_HPP
