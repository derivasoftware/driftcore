#include "drift/core/theme/Palette.hpp"

#include <utility>

namespace drift {
namespace core {
namespace theme {

Palette::Palette(std::vector<Token> tokens, std::map<std::string, std::vector<Token>> pages, std::string drawingStyleSheet,
                 std::vector<KindBadge> badges, std::string abstractBadge, std::set<std::string> abstractKinds,
                 std::map<std::string, std::string> pageStyleSheets)
    : tokens_(std::move(tokens)),
      pages_(std::move(pages)),
      drawingStyleSheet_(std::move(drawingStyleSheet)),
      badges_(std::move(badges)),
      abstractBadge_(std::move(abstractBadge)),
      abstractKinds_(std::move(abstractKinds)),
      pageStyleSheets_(std::move(pageStyleSheets)) {}

// The plain drawing: plantuml-render's contract (shared.ts STYLE) with no rule by kind. Every card's head and badge
// take the contract's default (--pr-head-class, --pr-badge-class), an abstract one its own; an edge is drawn whole.
Palette Palette::plain() {
  static const char* const kStylesheet = R"CSS(
  .pr-diagram { font-family: var(--pr-font, {{font-family}}); font-size: {{font-size}}px;
    --pr-text: {{text}}; --pr-muted: {{muted}}; --pr-stroke: {{stroke}}; --pr-edge: {{edge}}; --pr-box-fill: {{box-fill}}; --pr-container-fill: {{container-fill}}; --pr-container-stroke: {{container-stroke}};
    --pr-note-fill: {{note-fill}}; --pr-note-stroke: {{note-stroke}}; --pr-head-class: {{head-class}}; --pr-head-abstract: {{head-abstract}};
    --pr-badge-class: {{badge-class}}; --pr-badge-abstract: {{badge-abstract}};
    --pr-name: {{name}}; --pr-type: {{type}}; --pr-param: {{param}}; --pr-punct: {{punct}};
    --pr-vis-public: {{vis-public}}; --pr-vis-private: {{vis-private}}; --pr-vis-protected: {{vis-protected}}; --pr-vis-package: {{vis-package}};
    --pr-port-in: {{port-in}}; --pr-port-out: {{port-out}}; --pr-focus: {{focus}}; --pr-dimmed: {{dimmed}};
    --pr-stroke-width: {{stroke-width}}; --pr-container-stroke-width: {{container-stroke-width}}; --pr-edge-width: {{edge-width}}; --pr-edge-hit: {{edge-hit}}; }
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram, .pr-diagram:root:not([data-theme="light"]) { --pr-text: {{text:dark}}; --pr-muted: {{muted:dark}}; --pr-stroke: {{stroke:dark}}; --pr-edge: {{edge:dark}}; --pr-box-fill: {{box-fill:dark}}; --pr-container-fill: {{container-fill:dark}}; --pr-container-stroke: {{container-stroke:dark}};
    --pr-note-fill: {{note-fill:dark}}; --pr-note-stroke: {{note-stroke:dark}}; --pr-head-class: {{head-class:dark}}; --pr-head-abstract: {{head-abstract:dark}};
    --pr-badge-class: {{badge-class:dark}}; --pr-badge-abstract: {{badge-abstract:dark}};
    --pr-name: {{name:dark}}; --pr-type: {{type:dark}}; --pr-param: {{param:dark}}; --pr-punct: {{punct:dark}}; --pr-vis-public: {{vis-public:dark}}; --pr-vis-private: {{vis-private:dark}}; --pr-vis-protected: {{vis-protected:dark}}; --pr-vis-package: {{vis-package:dark}}; --pr-port-in: {{port-in:dark}}; --pr-port-out: {{port-out:dark}}; --pr-focus: {{focus:dark}}; --pr-dimmed: {{dimmed:dark}}; } }
  [data-theme="dark"] .pr-diagram { --pr-text: {{text:dark}}; --pr-muted: {{muted:dark}}; --pr-stroke: {{stroke:dark}}; --pr-edge: {{edge:dark}}; --pr-box-fill: {{box-fill:dark}}; --pr-container-fill: {{container-fill:dark}}; --pr-container-stroke: {{container-stroke:dark}};
    --pr-note-fill: {{note-fill:dark}}; --pr-note-stroke: {{note-stroke:dark}}; --pr-head-class: {{head-class:dark}}; --pr-head-abstract: {{head-abstract:dark}};
    --pr-badge-class: {{badge-class:dark}}; --pr-badge-abstract: {{badge-abstract:dark}};
    --pr-name: {{name:dark}}; --pr-type: {{type:dark}}; --pr-param: {{param:dark}}; --pr-punct: {{punct:dark}}; --pr-vis-public: {{vis-public:dark}}; --pr-vis-private: {{vis-private:dark}}; --pr-vis-protected: {{vis-protected:dark}}; --pr-vis-package: {{vis-package:dark}}; --pr-port-in: {{port-in:dark}}; --pr-port-out: {{port-out:dark}}; --pr-focus: {{focus:dark}}; --pr-dimmed: {{dimmed:dark}}; }
  .pr-diagram text { fill: var(--pr-text); }
  .pr-diagram rect, .pr-diagram line.pr-sep { shape-rendering: crispEdges; }
  .pr-diagram rect, .pr-diagram path, .pr-diagram line { vector-effect: non-scaling-stroke; }
  .pr-diagram .pr-box > rect { fill: var(--pr-box-fill); stroke: var(--pr-stroke); stroke-width: var(--pr-stroke-width); }
  .pr-diagram .pr-head { fill: var(--pr-head-class); stroke: none; }
  .pr-diagram .pr-abstract .pr-head { fill: var(--pr-head-abstract); }
  .pr-diagram .pr-badge { fill: var(--pr-badge-class); }
  .pr-diagram .pr-abstract .pr-badge { fill: var(--pr-badge-abstract); }
  .pr-diagram .pr-badge-text { fill: var(--pr-box-fill); font-size: 9.5px; font-weight: 700; }
  .pr-diagram .pr-offered .pr-badge-text { font-size: 8.5px; }
  .pr-diagram .pr-header { font-weight: 700; fill: var(--pr-name); }
  .pr-diagram .pr-abstract .pr-header { font-style: italic; }
  .pr-diagram .pr-stereo { fill: var(--pr-muted); font-size: 10.5px; }
  .pr-diagram .pr-sep { stroke: var(--pr-stroke); }
  .pr-diagram .pr-name { fill: var(--pr-name); }
  .pr-diagram .pr-type { fill: var(--pr-type); }
  .pr-diagram .pr-param { fill: var(--pr-param); }
  .pr-diagram .pr-punct { fill: var(--pr-punct); }
  .pr-diagram .pr-static { text-decoration: underline; }
  .pr-diagram .pr-abstract-member { font-style: italic; }
  .pr-diagram .pr-vis-public { fill: var(--pr-vis-public); }
  .pr-diagram .pr-vis-private { fill: var(--pr-vis-private); }
  .pr-diagram .pr-vis-protected { fill: var(--pr-vis-protected); }
  .pr-diagram .pr-vis-package { fill: var(--pr-vis-package); }
  .pr-diagram .pr-container > rect { fill: var(--pr-container-fill); stroke: var(--pr-container-stroke); stroke-width: var(--pr-container-stroke-width); }
  .pr-diagram .pr-container > .pr-header { fill: var(--pr-muted); font-weight: 600; font-size: 11px; letter-spacing: .4px; }
  .pr-diagram .pr-note path { fill: var(--pr-note-fill); stroke: var(--pr-note-stroke); }
  .pr-diagram .pr-notice rect { fill: var(--pr-container-fill); stroke: var(--pr-muted); stroke-dasharray: 5 3; }
  .pr-diagram .pr-notice text { fill: var(--pr-muted); font-style: italic; }
  .pr-diagram .pr-edge { stroke: var(--pr-edge); stroke-width: var(--pr-edge-width); fill: none; pointer-events: none; }
  .pr-diagram .pr-edge-hit { stroke: transparent; stroke-width: var(--pr-edge-hit, 12); fill: none; pointer-events: stroke; }
  .pr-diagram .pr-edge-label { fill: var(--pr-muted); font-size: 11px; paint-order: stroke; stroke: var(--pr-box-fill); stroke-width: 3px; stroke-linejoin: round; }
  .pr-diagram marker path { fill: var(--pr-box-fill); stroke: var(--pr-edge); }
  .pr-diagram marker .pr-filled { fill: var(--pr-edge); }
  .pr-diagram marker .pr-open { fill: none; }
  .pr-diagram { --pr-added: {{added}}; --pr-removed: {{removed}}; --pr-changed: {{changed}}; --pr-renamed: {{renamed}}; }
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram, .pr-diagram:root:not([data-theme="light"]) { --pr-added: {{added:dark}}; --pr-removed: {{removed:dark}}; --pr-changed: {{changed:dark}}; --pr-renamed: {{renamed:dark}}; } }
  [data-theme="dark"] .pr-diagram { --pr-added: {{added:dark}}; --pr-removed: {{removed:dark}}; --pr-changed: {{changed:dark}}; --pr-renamed: {{renamed:dark}}; }
  .pr-diagram .pr-change-added > rect { stroke: var(--pr-added); stroke-width: 2; }
  .pr-diagram .pr-change-added .pr-header { fill: var(--pr-added); }
  .pr-diagram .pr-change-removed > rect { stroke: var(--pr-removed); stroke-dasharray: 5 3; }
  .pr-diagram .pr-change-removed text { fill: var(--pr-removed); opacity: .8; }
  .pr-diagram .pr-change-removed .pr-head { fill: none; }
  .pr-diagram .pr-change-changed > rect { stroke: var(--pr-changed); stroke-width: 2; }
  .pr-diagram .pr-change-changed .pr-header { fill: var(--pr-changed); }
  .pr-diagram .pr-change-renamed > rect { stroke: var(--pr-renamed); stroke-width: 2; }
  .pr-diagram .pr-change-renamed .pr-header { fill: var(--pr-renamed); }
  .pr-diagram .pr-edge-change-added { stroke: var(--pr-added); stroke-width: 2; }
  .pr-diagram .pr-edge-change-removed { stroke: var(--pr-removed); stroke-dasharray: 3 3; }
  .pr-diagram .pr-edge-change-added + text, .pr-diagram .pr-edge-change-removed + text { font-weight: 700; }
  .pr-diagram .pr-edge-change-changed { stroke: var(--pr-changed); stroke-width: 2; } .pr-diagram .pr-edge-change-renamed { stroke: var(--pr-renamed); stroke-width: 2; }
)CSS";
  return Palette({
      {"added", "#15803d", "#4ade80"},
      {"badge-abstract", "#7c3aed", "#c4b5fd"},
      {"badge-class", "#4f46e5", "#a5b4fc"},
      {"box-fill", "#ffffff", "#1e293b"},
      {"changed", "#b45309", "#fbbf24"},
      {"container-fill", "#f8fafc", "#0f172a"},
      {"container-stroke", "#94a3b8", "#64748b"},
      {"container-stroke-width", "1", ""},
      {"dimmed", ".25", ".3"},
      {"edge", "#64748b", "#94a3b8"},
      {"edge-hit", "12", ""},
      {"edge-width", "1", ""},
      {"focus", "#c2730a", "#fbbf24"},
      {"frame-alt", "#4338ca", "#a5b4fc"},
      {"frame-loop", "#047857", "#6ee7b7"},
      {"frame-opt", "#b45309", "#fcd34d"},
      {"frame-other", "#334155", "#cbd5e1"},
      {"head-abstract", "#f5f3ff", "#4c1d95"},
      {"head-class", "#eef2ff", "#312e81"},
      {"muted", "#64748b", "#94a3b8"},
      {"name", "#0f172a", "#f8fafc"},
      {"note-fill", "#fffbeb", "#3b3418"},
      {"note-stroke", "#fcd34d", "#a16207"},
      {"param", "#475569", "#cbd5e1"},
      {"port-in", "#2563eb", "#60a5fa"},
      {"port-out", "#c2730a", "#fbbf24"},
      {"punct", "#94a3b8", "#64748b"},
      {"removed", "#b91c1c", "#f87171"},
      {"renamed", "#1d4ed8", "#93c5fd"},
      {"stroke", "#64748b", "#94a3b8"},
      {"stroke-width", "1", ""},
      {"text", "#1e293b", "#e2e8f0"},
      {"type", "#2563eb", "#7dd3fc"},
      {"vis-package", "#2563eb", "#60a5fa"},
      {"vis-private", "#dc2626", "#f87171"},
      {"vis-protected", "#d97706", "#fbbf24"},
      {"vis-public", "#16a34a", "#4ade80"},
                 },
                 {}, kStylesheet, {}, "", {});
}

}  // namespace theme
}  // namespace core
}  // namespace drift
