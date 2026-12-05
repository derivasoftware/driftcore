#ifndef DRIFTCORE_THEME_PALETTE_HPP
#define DRIFTCORE_THEME_PALETTE_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/theme/KindBadge.hpp"
#include "drift/core/theme/Token.hpp"

namespace drift {
namespace core {
namespace theme {

/// What a language brings to the theme (driftcore, LEAKS L8): its tokens and its pages' tokens, the stylesheet every
/// drawing carries (where each value goes, as {{name}} and {{name:dark}}; the theme puts the values in), the colour
/// of each kind's badge in a terminal, and the stylesheet of each of its pages, by the page's name (DS-592). The theme keeps the mechanism: the filling, the font and its measures, and the
/// terminal's roles. plain() is a palette that names no language's kind: neutral tokens and a stylesheet with no rule
/// by kind.
/// A palette a theme is made from must hold the tokens muted, type, vis-public, vis-private, vis-protected and
/// badge-abstract, each with its light colour written #rrggbb (the old diff mark's four went with it, DS-880): the Theme's
/// constructor throws std::invalid_argument otherwise, and names the token (REQ-00844-1).
class Palette {
 public:
  using Badge = KindBadge;

  /// `pageStyleSheets` names a page's stylesheet by the page's name, written as the drawing's is; a language with no
  /// page of its own hands none.
  Palette(std::vector<Token> tokens, std::map<std::string, std::vector<Token>> pages, std::string drawingStyleSheet,
          std::vector<KindBadge> badges, std::string abstractBadge, std::set<std::string> abstractKinds,
          std::map<std::string, std::string> pageStyleSheets = {});
  /// A palette that names no language's kind.
  static Palette plain();

  const std::vector<Token>& tokens() const { return tokens_; }
  const std::map<std::string, std::vector<Token>>& pages() const { return pages_; }
  const std::string& drawingStyleSheet() const { return drawingStyleSheet_; }
  const std::vector<KindBadge>& badges() const { return badges_; }
  /// The badge colour of an abstract box of one of abstractKinds().
  const std::string& abstractBadge() const { return abstractBadge_; }
  const std::set<std::string>& abstractKinds() const { return abstractKinds_; }
  /// Each page's stylesheet, before its values are put in, by the page's name.
  const std::map<std::string, std::string>& pageStyleSheets() const { return pageStyleSheets_; }

 private:
  std::vector<Token> tokens_;
  std::map<std::string, std::vector<Token>> pages_;
  std::string drawingStyleSheet_;
  std::vector<KindBadge> badges_;
  std::string abstractBadge_;
  std::set<std::string> abstractKinds_;
  std::map<std::string, std::string> pageStyleSheets_;
};

}  // namespace theme
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_THEME_PALETTE_HPP
