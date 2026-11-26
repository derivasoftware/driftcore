#ifndef DRIFTCORE_THEME_TOKEN_HPP
#define DRIFTCORE_THEME_TOKEN_HPP

#include <string>

namespace drift {
namespace core {
namespace theme {

/// One token of the theme: its name in the --pr-* contract (without --pr-), its light value and its dark one ("" when
/// a dark page uses the light value).
struct Token {
  std::string name;
  std::string light;
  std::string dark;
};

}  // namespace theme
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_THEME_TOKEN_HPP
