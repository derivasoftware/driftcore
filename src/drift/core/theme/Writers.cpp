#include "drift/core/theme/Writers.hpp"

#include <stdexcept>
#include <utility>

namespace drift {
namespace core {
namespace theme {

const char* const SequenceStyleSheet::kStylesheet = R"CSS(
  .pr-diagram .pr-lifeline-line { stroke: var(--pr-stroke); stroke-dasharray: 4 4; }
  .pr-diagram .pr-lifeline-head > rect { fill: var(--pr-head-class); stroke: var(--pr-stroke); }
  .pr-diagram .pr-actor circle, .pr-diagram .pr-actor path { fill: none; stroke: var(--pr-text); stroke-width: 1.4; stroke-linecap: round; }
  .pr-diagram .pr-msg { stroke: var(--pr-edge); fill: none; pointer-events: none; }
  .pr-diagram .pr-msg-dashed { stroke-dasharray: 6 4; }
  .pr-diagram .pr-msg-label { fill: var(--pr-text); font-size: 11.5px; text-anchor: middle; paint-order: stroke; stroke: var(--pr-box-fill); stroke-width: 3px; stroke-linejoin: round; }
  .pr-diagram .pr-msg-self .pr-msg-label { text-anchor: start; }
  .pr-diagram { --pr-frame-alt: {{frame-alt}}; --pr-frame-loop: {{frame-loop}}; --pr-frame-opt: {{frame-opt}}; --pr-frame-other: {{frame-other}}; }
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram, .pr-diagram:root:not([data-theme="light"]) { --pr-frame-alt: {{frame-alt:dark}}; --pr-frame-loop: {{frame-loop:dark}}; --pr-frame-opt: {{frame-opt:dark}}; --pr-frame-other: {{frame-other:dark}}; } }
  [data-theme="dark"] .pr-diagram { --pr-frame-alt: {{frame-alt:dark}}; --pr-frame-loop: {{frame-loop:dark}}; --pr-frame-opt: {{frame-opt:dark}}; --pr-frame-other: {{frame-other:dark}}; }
  .pr-diagram .pr-frame { --pr-frame: var(--pr-frame-other); }
  .pr-diagram .pr-frame-alt { --pr-frame: var(--pr-frame-alt); }
  .pr-diagram .pr-frame-loop { --pr-frame: var(--pr-frame-loop); }
  .pr-diagram .pr-frame-opt { --pr-frame: var(--pr-frame-opt); }
  .pr-diagram .pr-frame > rect { fill: none; stroke: var(--pr-frame); stroke-width: 1.6px; }
  .pr-diagram .pr-frame-tab { fill: var(--pr-frame); stroke: none; }
  .pr-diagram .pr-frame-label { font-weight: 700; fill: var(--pr-box-fill); font-size: 11px; letter-spacing: .3px; }
  .pr-diagram .pr-frame-cond { fill: var(--pr-text); font-size: 11px; }
  .pr-diagram .pr-frame-divider { stroke: var(--pr-frame); stroke-dasharray: 5 4; stroke-width: 1.2px; }
  .pr-diagram .pr-expandable { cursor: pointer; }
  .pr-diagram .pr-toggle { fill: var(--pr-muted); font-size: 10px; display: none; }
  .pr-diagram[data-wired] .pr-toggle-open { display: inline; }
  .pr-diagram[data-wired] .pr-collapsed .pr-toggle-open { display: none; }
  .pr-diagram[data-wired] .pr-collapsed .pr-toggle-closed { display: inline; }
  .pr-diagram .pr-collapsed .pr-msg-label { font-weight: 700; }
  .pr-diagram.pr-focusing .pr-row, .pr-diagram.pr-focusing .pr-lifeline, .pr-diagram.pr-focusing .pr-frame { opacity: var(--pr-dimmed, .25); transition: opacity .12s; }
  .pr-diagram.pr-focusing .pr-focus { opacity: 1; }
  .pr-diagram .pr-link:hover .pr-msg-label, .pr-diagram .pr-link:hover .pr-header { text-decoration: underline; }
  .pr-diagram .pr-row.pr-change-added .pr-msg { stroke: var(--pr-added); stroke-width: 2; }
  .pr-diagram .pr-row.pr-change-added .pr-msg-label { fill: var(--pr-added); font-weight: 700; }
  .pr-diagram .pr-row.pr-change-removed .pr-msg { stroke: var(--pr-removed); stroke-dasharray: 3 3; }
  .pr-diagram .pr-row.pr-change-removed .pr-msg-label { fill: var(--pr-removed); text-decoration: line-through; }
  .pr-diagram .pr-row.pr-change-changed .pr-msg { stroke: var(--pr-changed); stroke-width: 2; }
  .pr-diagram .pr-row.pr-change-changed .pr-msg-label { fill: var(--pr-changed); font-weight: 700; }
  .pr-diagram .pr-lifeline.pr-change-renamed .pr-header { fill: var(--pr-renamed); }
  .pr-diagram .pr-lifeline.pr-change-added .pr-header { fill: var(--pr-added); }
)CSS";

// the drawing's stylesheet is the language's, handed to the theme in its palette (driftcore L8)
std::string SvgStyleSheet::write(const Theme& theme) const { return theme.filled(theme.drawingStyleSheet(), theme.tokens()); }

std::string SequenceStyleSheet::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.tokens()); }

PageVariables::PageVariables(std::string page) : page_(std::move(page)) {}

// the page's stylesheet is the language's, handed to the theme in its palette with the page's tokens (DS-592)
std::string PageVariables::write(const Theme& theme) const { return theme.filled(theme.pageStyleSheet(page_), theme.page(page_)); }

std::map<std::string, std::unique_ptr<IThemeWriter>> ThemeWriterFactory::of() {
  std::map<std::string, std::unique_ptr<IThemeWriter>> out;
  out["svg"] = std::make_unique<SvgStyleSheet>();
  out["sequence"] = std::make_unique<SequenceStyleSheet>();
  return out;
}

std::map<std::string, std::unique_ptr<IThemeWriter>> ThemeWriterFactory::of(const Theme& theme) {
  std::map<std::string, std::unique_ptr<IThemeWriter>> out = of();
  for (const auto& page : theme.pageStyleSheets()) out[page.first] = std::make_unique<PageVariables>(page.first);
  return out;
}

}  // namespace theme
}  // namespace core
}  // namespace drift
