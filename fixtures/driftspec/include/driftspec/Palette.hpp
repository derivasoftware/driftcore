#ifndef DRIFTSPEC_PALETTE_HPP
#define DRIFTSPEC_PALETTE_HPP

#include "drift/core/theme/Palette.hpp"

namespace driftspec {

/// Where each value goes in every DriftSpec drawing: plantuml-render's contract (shared.ts STYLE), a rule per kind.
inline const char* const kDrawingStyleSheet = R"CSS(
  .pr-diagram { font-family: var(--pr-font, {{font-family}}); font-size: {{font-size}}px;
    --pr-text: {{text}}; --pr-muted: {{muted}}; --pr-stroke: {{stroke}}; --pr-edge: {{edge}}; --pr-box-fill: {{box-fill}}; --pr-container-fill: {{container-fill}}; --pr-container-stroke: {{container-stroke}};
    --pr-note-fill: {{note-fill}}; --pr-note-stroke: {{note-stroke}}; --pr-head-class: {{head-class}}; --pr-head-interface: {{head-interface}}; --pr-head-enum: {{head-enum}}; --pr-head-function: {{head-function}}; --pr-head-abstract: {{head-abstract}};
    --pr-badge-class: {{badge-class}}; --pr-badge-interface: {{badge-interface}}; --pr-badge-enum: {{badge-enum}}; --pr-badge-function: {{badge-function}}; --pr-badge-abstract: {{badge-abstract}}; --pr-badge-dataclass: {{badge-dataclass}}; --pr-badge-requirement: {{badge-requirement}}; --pr-badge-verification: {{badge-verification}}; --pr-badge-constraint: {{badge-constraint}};
    --pr-name: {{name}}; --pr-type: {{type}}; --pr-param: {{param}}; --pr-punct: {{punct}};
    --pr-vis-public: {{vis-public}}; --pr-vis-private: {{vis-private}}; --pr-vis-protected: {{vis-protected}}; --pr-vis-package: {{vis-package}};
    --pr-port-in: {{port-in}}; --pr-port-out: {{port-out}}; --pr-focus: {{focus}}; --pr-dimmed: {{dimmed}};
    --pr-stroke-width: {{stroke-width}}; --pr-container-stroke-width: {{container-stroke-width}}; --pr-edge-width: {{edge-width}}; --pr-edge-hit: {{edge-hit}}; }
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram { --pr-text: {{text:dark}}; --pr-muted: {{muted:dark}}; --pr-stroke: {{stroke:dark}}; --pr-edge: {{edge:dark}}; --pr-box-fill: {{box-fill:dark}}; --pr-container-fill: {{container-fill:dark}}; --pr-container-stroke: {{container-stroke:dark}};
    --pr-note-fill: {{note-fill:dark}}; --pr-note-stroke: {{note-stroke:dark}}; --pr-head-class: {{head-class:dark}}; --pr-head-interface: {{head-interface:dark}}; --pr-head-enum: {{head-enum:dark}}; --pr-head-function: {{head-function:dark}}; --pr-head-abstract: {{head-abstract:dark}};
    --pr-badge-class: {{badge-class:dark}}; --pr-badge-interface: {{badge-interface:dark}}; --pr-badge-enum: {{badge-enum:dark}}; --pr-badge-function: {{badge-function:dark}}; --pr-badge-abstract: {{badge-abstract:dark}}; --pr-badge-dataclass: {{badge-dataclass:dark}}; --pr-badge-requirement: {{badge-requirement:dark}}; --pr-badge-verification: {{badge-verification:dark}}; --pr-badge-constraint: {{badge-constraint:dark}};
    --pr-name: {{name:dark}}; --pr-type: {{type:dark}}; --pr-param: {{param:dark}}; --pr-punct: {{punct:dark}}; --pr-vis-public: {{vis-public:dark}}; --pr-vis-private: {{vis-private:dark}}; --pr-vis-protected: {{vis-protected:dark}}; --pr-vis-package: {{vis-package:dark}}; --pr-port-in: {{port-in:dark}}; --pr-port-out: {{port-out:dark}}; --pr-focus: {{focus:dark}}; --pr-dimmed: {{dimmed:dark}}; } }
  [data-theme="dark"] .pr-diagram { --pr-text: {{text:dark}}; --pr-muted: {{muted:dark}}; --pr-stroke: {{stroke:dark}}; --pr-edge: {{edge:dark}}; --pr-box-fill: {{box-fill:dark}}; --pr-container-fill: {{container-fill:dark}}; --pr-container-stroke: {{container-stroke:dark}};
    --pr-note-fill: {{note-fill:dark}}; --pr-note-stroke: {{note-stroke:dark}}; --pr-head-class: {{head-class:dark}}; --pr-head-interface: {{head-interface:dark}}; --pr-head-enum: {{head-enum:dark}}; --pr-head-function: {{head-function:dark}}; --pr-head-abstract: {{head-abstract:dark}};
    --pr-badge-class: {{badge-class:dark}}; --pr-badge-interface: {{badge-interface:dark}}; --pr-badge-enum: {{badge-enum:dark}}; --pr-badge-function: {{badge-function:dark}}; --pr-badge-abstract: {{badge-abstract:dark}}; --pr-badge-dataclass: {{badge-dataclass:dark}}; --pr-badge-requirement: {{badge-requirement:dark}}; --pr-badge-verification: {{badge-verification:dark}}; --pr-badge-constraint: {{badge-constraint:dark}};
    --pr-name: {{name:dark}}; --pr-type: {{type:dark}}; --pr-param: {{param:dark}}; --pr-punct: {{punct:dark}}; --pr-vis-public: {{vis-public:dark}}; --pr-vis-private: {{vis-private:dark}}; --pr-vis-protected: {{vis-protected:dark}}; --pr-vis-package: {{vis-package:dark}}; --pr-port-in: {{port-in:dark}}; --pr-port-out: {{port-out:dark}}; --pr-focus: {{focus:dark}}; --pr-dimmed: {{dimmed:dark}}; }
  .pr-diagram text { fill: var(--pr-text); }
  .pr-diagram rect, .pr-diagram line.pr-sep { shape-rendering: crispEdges; }
  .pr-diagram rect, .pr-diagram path, .pr-diagram line { vector-effect: non-scaling-stroke; }
  .pr-diagram .pr-box > rect { fill: var(--pr-box-fill); stroke: var(--pr-stroke); stroke-width: var(--pr-stroke-width); }
  .pr-diagram .pr-head { fill: var(--pr-head-class); stroke: none; }
  .pr-diagram .pr-classifier-interface .pr-head { fill: var(--pr-head-interface); }
  .pr-diagram .pr-classifier-enum .pr-head { fill: var(--pr-head-enum); }
  .pr-diagram .pr-abstract .pr-head { fill: var(--pr-head-abstract); }
  .pr-diagram .pr-classifier-requirement .pr-head { fill: var(--pr-head-function); }
  .pr-diagram .pr-classifier-requirement .pr-badge { fill: var(--pr-badge-requirement); }
  .pr-diagram .pr-classifier-verification .pr-head { fill: var(--pr-head-interface); }
  .pr-diagram .pr-classifier-verification .pr-badge { fill: var(--pr-badge-verification); }
  .pr-diagram .pr-classifier-constraint .pr-head { fill: var(--pr-head-enum); }
  .pr-diagram .pr-classifier-constraint .pr-badge { fill: var(--pr-badge-constraint); }
  .pr-diagram .pr-badge { fill: var(--pr-badge-class); }
  .pr-diagram .pr-classifier-interface .pr-badge { fill: var(--pr-badge-interface); }
  .pr-diagram .pr-classifier-enum .pr-badge { fill: var(--pr-badge-enum); }
  .pr-diagram .pr-classifier-dataclass .pr-badge { fill: var(--pr-badge-dataclass); }
  .pr-diagram .pr-abstract .pr-badge { fill: var(--pr-badge-abstract); }
  .pr-diagram .pr-badge-text { fill: var(--pr-box-fill); font-size: 9.5px; font-weight: 700; }
  .pr-diagram .pr-offered .pr-badge-text { font-size: 8.5px; }
  .pr-diagram .pr-classifier-function .pr-badge { fill: var(--pr-badge-function); }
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
  .pr-diagram .pr-edge-realization, .pr-diagram .pr-edge-dependency, .pr-diagram .pr-edge-attachment { stroke-dasharray: 6 4; }
  .pr-diagram .pr-edge-label { fill: var(--pr-muted); font-size: 11px; paint-order: stroke; stroke: var(--pr-box-fill); stroke-width: 3px; stroke-linejoin: round; }
  .pr-diagram marker path { fill: var(--pr-box-fill); stroke: var(--pr-edge); }
  .pr-diagram marker .pr-filled { fill: var(--pr-edge); }
  .pr-diagram marker .pr-open { fill: none; }
  .pr-diagram { --pr-added: {{added}}; --pr-removed: {{removed}}; --pr-changed: {{changed}}; --pr-renamed: {{renamed}}; }
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram { --pr-added: {{added:dark}}; --pr-removed: {{removed:dark}}; --pr-changed: {{changed:dark}}; --pr-renamed: {{renamed:dark}}; } }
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

/// DriftSpec's palette (driftcore L8), for the core's tests: its tokens and its pages' tokens, the stylesheet its
/// drawings carry with a rule per kind, and each kind's badge in a terminal. DriftSpec itself hands the theme the same.
inline const drift::core::theme::Palette& palette() {
  using drift::core::theme::Palette;
  static const Palette p(
      {
      {"text", "#1e293b", "#e2e8f0"},
      {"muted", "#64748b", "#94a3b8"},
      {"stroke", "#64748b", "#94a3b8"},
      {"edge", "#64748b", "#94a3b8"},
      {"box-fill", "#ffffff", "#1e293b"},
      {"container-fill", "#f8fafc", "#0f172a"},
      {"container-stroke", "#94a3b8", "#64748b"},
      {"note-fill", "#fffbeb", "#3b3418"},
      {"note-stroke", "#fcd34d", "#a16207"},
      {"head-class", "#eef2ff", "#312e81"},
      {"head-interface", "#ecfdf5", "#064e3b"},
      {"head-enum", "#fff7ed", "#78350f"},
      {"head-function", "#f1f5f9", "#334155"},
      {"head-abstract", "#f5f3ff", "#4c1d95"},
      {"badge-class", "#4f46e5", "#a5b4fc"},
      {"badge-interface", "#be185d", "#f9a8d4"},
      {"badge-enum", "#047857", "#6ee7b7"},
      {"badge-function", "#475569", "#cbd5e1"},
      {"badge-abstract", "#7c3aed", "#c4b5fd"},
      {"badge-dataclass", "#b45309", "#fcd34d"},
      {"badge-requirement", "#475569", "#cbd5e1"},
      {"badge-verification", "#059669", "#6ee7b7"},
      {"badge-constraint", "#d97706", "#fcd34d"},
      {"name", "#0f172a", "#f8fafc"},
      {"type", "#2563eb", "#7dd3fc"},
      {"param", "#475569", "#cbd5e1"},
      {"punct", "#94a3b8", "#64748b"},
      {"vis-public", "#16a34a", "#4ade80"},
      {"vis-private", "#dc2626", "#f87171"},
      {"vis-protected", "#d97706", "#fbbf24"},
      {"vis-package", "#2563eb", "#60a5fa"},
      {"port-in", "#2563eb", "#60a5fa"},
      {"port-out", "#c2730a", "#fbbf24"},
      {"focus", "#c2730a", "#fbbf24"},
      {"dimmed", ".25", ".3"},
      {"stroke-width", "1", ""},
      {"container-stroke-width", "1", ""},
      {"edge-width", "1", ""},
      {"edge-hit", "12", ""},
      {"added", "#15803d", "#4ade80"},
      {"removed", "#b91c1c", "#f87171"},
      {"changed", "#b45309", "#fbbf24"},
      {"renamed", "#1d4ed8", "#93c5fd"},
      {"frame-alt", "#4338ca", "#a5b4fc"},
      {"frame-loop", "#047857", "#6ee7b7"},
      {"frame-opt", "#b45309", "#fcd34d"},
      {"frame-other", "#334155", "#cbd5e1"},
      },
      {
          {"viewer",
           {
               {"bg", "#f6f4ef", "#151618"},
               {"panel", "#fffdf8", "#1d1f22"},
               {"fg", "#1d1c1a", "#e8e6e1"},
               {"muted", "#6b675f", "#9a968d"},
               {"line", "#d6d0c3", "#3a3d42"},
               {"soft", "#ece8de", "#26292d"},
               {"accent", "#2f5d8a", "#7fb0e0"},
               {"accent-soft", "#d6e4f2", "#203a55"},
               {"req", "#8a4b2f", "#e3a27f"},
               {"req-soft", "#f3e3d8", "#3a271d"},
               {"priv", "#8c8579", "#857f75"},
               {"pkg", "#efe9dc", "#1a1c1f"},
               {"mod", "#f8f5ee", "#212427"},
               {"ifc", "#e3edf7", "#1c2a37"},
               {"k-class", "#4f46e5", "#a5b4fc"},
               {"k-function", "#475569", "#cbd5e1"},
               {"k-dataclass", "#b45309", "#fcd34d"},
               {"k-enum", "#047857", "#6ee7b7"},
               {"k-interface", "#be185d", "#f9a8d4"},
               {"k-abstract", "#7c3aed", "#c4b5fd"},
               {"ok", "#2f8a4a", "#6cc68a"},
               {"warn", "#d9822b", "#f0a35a"},
               {"bad", "#c0392b", "#f07a6a"},
               {"r-owns", "#c2185b", "#f06292"},
               {"r-agg", "#00838f", "#4dd0e1"},
               {"r-uses", "#5c6bc0", "#9fa8da"},
               {"r-calls", "#c62828", "#ef7f7f"},
               {"you", "#2f62c9", ""},
               {"shadow", "rgba(0,0,0,.18)", ""},
               {"shadow-pop", "rgba(0,0,0,.2)", ""},
               {"shadow-soft", "rgba(0,0,0,.12)", ""},
           }},
          {"viewer-night",
           {
               {"bg", "#0e1116", ""},
               {"panel", "#161b22", ""},
               {"fg", "#e6edf3", ""},
               {"muted", "#8b949e", ""},
               {"line", "#30363d", ""},
               {"soft", "#1f242c", ""},
               {"accent", "#58a6ff", ""},
               {"accent-soft", "#1b2b44", ""},
               {"req", "#f0a07a", ""},
               {"req-soft", "#3a2418", ""},
               {"priv", "#7d8590", ""},
               {"pkg", "#12161c", ""},
               {"mod", "#181d24", ""},
               {"ifc", "#15263a", ""},
               {"k-class", "#a5b4fc", ""},
               {"k-function", "#cbd5e1", ""},
               {"k-dataclass", "#fcd34d", ""},
               {"k-enum", "#6ee7b7", ""},
               {"k-interface", "#f9a8d4", ""},
               {"k-abstract", "#c4b5fd", ""},
               {"r-owns", "#f778ba", ""},
               {"r-agg", "#39c5cf", ""},
               {"r-uses", "#a5b4fc", ""},
               {"r-calls", "#ff7b72", ""},
               {"ok", "#3fb950", ""},
               {"warn", "#f0883e", ""},
               {"bad", "#ff7b72", ""},
               {"you", "#2f62c9", ""},
               {"shadow", "rgba(0,0,0,.18)", ""},
               {"shadow-pop", "rgba(0,0,0,.2)", ""},
               {"shadow-soft", "rgba(0,0,0,.12)", ""},
           }},
          {"live",
           {
               {"bg", "#f4f6f8", "#12161b"},
               {"panel", "#fff", "#1a2027"},
               {"fg", "#1b2129", "#e4e9ef"},
               {"muted", "#5a6573", "#9aa6b4"},
               {"line", "#d5dbe2", "#2f3943"},
               {"accent", "#d9822b", "#f0a35a"},
               {"ok", "#2f8a4a", "#6cc68a"},
               {"err", "#c2410c", "#f08a5d"},
               {"warn", "#a16207", "#e3b341"},
               {"info", "#0e7490", "#5cc8d9"},
               {"sel", "#2f62c9", "#7aa2f2"},
               {"on-sel", "#fff", ""},
           }},
          {"playground",
           {
               {"page", "#f7f7f7", "#111111"},
               {"bg", "#eeeeee", "#171717"},
               {"panel", "#ffffff", "#202020"},
               {"raised", "#ffffff", "#2a2a2a"},
               {"line", "#dcdcdc", "#333333"},
               {"rule", "#9a9a9a", "#5a5a5a"},
               {"fg", "#1d1d1d", "#e9e9e9"},
               {"muted", "#6a6a6a", "#929292"},
               {"faint", "#9e9e9e", "#676767"},
               {"soft", "#f2f2f2", "#2a2a2a"},
               {"accent", "#1d1d1d", "#e9e9e9"},
               {"c-req", "#168a4d", "#4fd08a"},
               {"c-cst", "#7a3fd6", "#b58cff"},
               {"c-rule", "#a47a00", "#f0cd3c"},
               {"c-seq", "#1f6fd6", "#5aa9ff"},
               {"c-state", "#0b8794", "#36c9d6"},
               {"c-fail", "#cf4a14", "#ff8552"},
               {"k-class", "#4f46e5", "#a5b4fc"},
               {"k-interface", "#be185d", "#f9a8d4"},
               {"k-dataclass", "#b45309", "#fcd34d"},
               {"k-enum", "#047857", "#6ee7b7"},
               {"k-function", "#475569", "#cbd5e1"},
               {"k-abstract", "#7c3aed", "#c4b5fd"},
               {"s-fn", "#795e26", "#dcdcaa"},
               {"s-pn", "#001080", "#9cdcfe"},
               {"s-ty", "#267f99", "#4ec9b0"},
               {"s-kw", "#af00db", "#c586c0"},
               {"s-str", "#a31515", "#ce9178"},
               {"v-pub", "#1e8e3e", "#56c271"},
               {"v-prot", "#a67c00", "#e6c84a"},
               {"v-priv", "#d1343f", "#f0616d"},
               {"r-inherits", "#6b46c1", "#c9a8ff"},
               {"r-has", "#9a6b00", "#ffd166"},
               {"r-refers", "#0f766e", "#6fd6c4"},
               {"r-uses", "#1d5fbf", "#8fbcff"},
               {"brand", "#6B3FB8", "#B79CF0"},
               {"on-brand", "#ffffff", "#151618"},
               {"coach", "#6b3fb8", "#b79cf0"},
               {"on-coach", "#f6f4ef", "#151618"},
               {"shadow-card", "rgba(0,0,0,.22)", "rgba(0,0,0,.55)"},
               {"shadow-float", "", "rgba(0,0,0,.35)"},
               {"eye", "", "#fff"},
               {"pupil", "", "#151618"},
           }},
          {"design-page",
           {
               {"bg", "#eef1ee", "#0f1614"},
               {"panel", "#fbfcfa", "#161f1c"},
               {"ink", "#18211e", "#e4ebe7"},
               {"muted", "#5d6b65", "#93a39c"},
               {"rule", "#cfd7d1", "#2b3833"},
               {"accent", "#0b6e69", "#58c4b8"},
               {"accent-soft", "#d5ebe7", "#1b3a36"},
               {"mark", "#fdf0c4", "#4a3f14"},
               {"warn", "#a8530a", "#e5a15e"},
               {"kw", "#7a3e9d", "#c79bf0"},
               {"ty", "#0b6e69", "#58c4b8"},
               {"id", "#a8530a", "#e5a15e"},
               {"cm", "#7a8880", "#7d8d86"},
               {"st", "#2f6f3e", "#8fce9d"},
               {"ar", "#5d6b65", "#93a39c"},
           }},
      },
      kDrawingStyleSheet,
      // each kind's badge in a terminal (DS-441); a box that names no classifier is a class
      {{"class", "34"}, {"", "34"}, {"interface", "35"}, {"enum", "32"}, {"dataclass", "33"}, {"function", "2"},
       {"requirement", "35"}, {"verification", "32"}, {"constraint", "33"}},
      "35", {"", "class"});  // an abstract class, named or not, wears the abstract badge
  return p;
}

}  // namespace driftspec

#endif  // DRIFTSPEC_PALETTE_HPP
