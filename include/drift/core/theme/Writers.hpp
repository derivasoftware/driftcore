#ifndef DRIFTCORE_THEME_WRITERS_HPP
#define DRIFTCORE_THEME_WRITERS_HPP

#include <map>
#include <memory>
#include <string>

#include "drift/core/theme/Theme.hpp"

namespace drift {
namespace core {
namespace theme {

/// What writes the theme in one form a drawing or a page reads (DS-393): it holds where the values go, never a value.
class IThemeWriter {
 public:
  virtual ~IThemeWriter() = default;
/// The form this writer writes, with `theme`'s values put in.
  virtual std::string write(const Theme& theme) const = 0;
};

/// The stylesheet every SVG carries: the --pr-* contract of plantuml-render, light, and dark twice (for a page that
/// follows the system and for one that sets data-theme), then the rules that read the tokens.
class SvgStyleSheet : public IThemeWriter {
 public:
  /// The theme's drawing stylesheet with the theme's values put in: the language's (driftcore L8), or the plain one.
  std::string write(const Theme& theme) const override;
};

/// What a sequence's SVG adds to it: lifelines, rows, frames and their tokens.
class SequenceStyleSheet : public IThemeWriter {
 public:
  std::string write(const Theme& theme) const override;

 private:
  static const char* const kStylesheet;  ///< where each value goes; the values are the theme's (DS-477)
};

/// A page's variables (DS-592): the stylesheet the language hands for the page, with the page's tokens put in. The
/// page is the language's (a viewer, a live page, a playground); the core keeps only the filling.
class PageVariables : public IThemeWriter {
 public:
  explicit PageVariables(std::string page);
  /// A page the theme has no stylesheet or no tokens for is a logic error.
  std::string write(const Theme& theme) const override;
  const std::string& page() const { return page_; }

 private:
  std::string page_;
};

/// The one place that names the writers, by the form they write: "svg", "sequence", and each page by its name.
class ThemeWriterFactory {
 public:
  /// The drawing's writers: "svg" and "sequence".
  static std::map<std::string, std::unique_ptr<IThemeWriter>> of();
  /// The drawing's writers and one PageVariables for each page `theme` has a stylesheet for, by the page's name.
  static std::map<std::string, std::unique_ptr<IThemeWriter>> of(const Theme& theme);
};

}  // namespace theme
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_THEME_WRITERS_HPP
