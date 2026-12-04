#include "drift/core/theme/Theme.hpp"

#include <algorithm>
#include <stdexcept>

namespace drift {
namespace core {
namespace theme {

Theme::Theme() : Theme(Palette::plain()) {}

Theme::Theme(const Palette& palette)
    : tokens_(palette.tokens()),
      pages_(palette.pages()),
      pageStyleSheets_(palette.pageStyleSheets()),
      drawingStyleSheet_(palette.drawingStyleSheet()),
      abstractBadge_(palette.abstractBadge()),
      abstractKinds_(palette.abstractKinds()),
      font_{"\"JetBrains Mono\", \"Cascadia Code\", \"SFMono-Regular\", Menlo, Consolas, ui-monospace, monospace", 12, {8, 18, 7}, {1, 1, 1}},
      terminal_{
          {Role::muted, "2", "muted"},
          {Role::name, "1", ""},
          {Role::type, "34", "type"},
          {Role::publicMember, "32", "vis-public"},
          {Role::privateMember, "31", "vis-private"},
          {Role::protectedMember, "33", "vis-protected"},
          {Role::badge, "35", "badge-abstract"},
          {Role::note, "33", ""},
          {Role::container, "2", ""},
          {Role::edge, "", ""},
          {Role::added, "32", "added"},
          {Role::removed, "31", "removed"},
          {Role::renamed, "34", "renamed"},
          {Role::changed, "33", "changed"},
          {Role::against, "31", ""},
      } {
  for (const auto& b : palette.badges()) badges_[b.kind] = b.sgr;
  for (const auto& t : terminal_) {  // every token a role names is checked; a code takes the colour of the first one
    if (t.token.empty()) continue;
    const auto found = std::find_if(tokens_.begin(), tokens_.end(), [&t](const Token& token) { return token.name == t.token; });
    if (found == tokens_.end()) throw std::invalid_argument("the palette has no token " + t.token + ", which the theme needs");
    const std::string& light = found->light;
    if (light.size() != 7 || light[0] != '#' || light.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos)
      throw std::invalid_argument("the palette's token " + t.token + " is \"" + light + "\": its light colour must be written #rrggbb");
    if (t.sgr.empty() || cellColours_.count(t.sgr)) continue;
    cellColours_[t.sgr] = static_cast<std::uint32_t>(std::stoul(light.substr(1), nullptr, 16));
  }
}

const Token& Theme::token(const std::string& name) const {
  for (const auto& t : tokens_)
    if (t.name == name) return t;
  throw std::logic_error("the theme has no token " + name);
}

const std::vector<Token>& Theme::page(const std::string& name) const {
  const auto p = pages_.find(name);
  if (p == pages_.end()) throw std::logic_error("the theme has no page " + name);
  return p->second;
}

const std::string& Theme::pageStyleSheet(const std::string& name) const {
  const auto p = pageStyleSheets_.find(name);
  if (p == pageStyleSheets_.end()) throw std::logic_error("the theme has no stylesheet for the page " + name);
  return p->second;
}

const std::string& Theme::sgr(Role role) const {
  for (const auto& t : terminal_)
    if (t.role == role) return t.sgr;
  throw std::logic_error("the theme has no terminal colour for a role");
}

std::string Theme::filled(const std::string& stylesheet, const std::vector<Token>& tokens) const {
  const Font& font = font_;
  std::string out;
  out.reserve(stylesheet.size() + stylesheet.size() / 4);
  std::size_t at = 0;
  while (true) {
    const std::size_t open = stylesheet.find("{{", at);
    if (open == std::string::npos) break;
    const std::size_t close = stylesheet.find("}}", open);
    if (close == std::string::npos) throw std::logic_error("a placeholder of the stylesheet is not closed");
    out.append(stylesheet, at, open - at);
    std::string name = stylesheet.substr(open + 2, close - open - 2);
    if (name == "font-family") {
      out += font.family;
    } else if (name == "font-size") {
      out += std::to_string(font.sizePx);
    } else {
      const bool dark = name.size() > 5 && name.compare(name.size() - 5, 5, ":dark") == 0;
      if (dark) name.resize(name.size() - 5);
      const Token* token = nullptr;
      for (const auto& t : tokens)
        if (t.name == name) token = &t;
      if (token == nullptr) throw std::logic_error("the theme has no token " + name);
      out += dark && !token->dark.empty() ? token->dark : token->light;
    }
    at = close + 2;
  }
  out.append(stylesheet, at, std::string::npos);
  return out;
}

}  // namespace theme
}  // namespace core
}  // namespace drift
