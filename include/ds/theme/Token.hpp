#ifndef DRIFTSPEC_THEME_TOKEN_HPP
#define DRIFTSPEC_THEME_TOKEN_HPP

#include <string>

namespace ds {
namespace theme {

/// One token of the theme: its name in the --pr-* contract (without --pr-), its light value and its dark one ("" when
/// a dark page uses the light value).
struct Token {
  std::string name;
  std::string light;
  std::string dark;
};

}  // namespace theme
}  // namespace ds

#endif  // DRIFTSPEC_THEME_TOKEN_HPP
