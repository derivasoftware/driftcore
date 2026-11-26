#include "drift/core/theme/Writers.hpp"

#include <stdexcept>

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
  @media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) .pr-diagram { --pr-frame-alt: {{frame-alt:dark}}; --pr-frame-loop: {{frame-loop:dark}}; --pr-frame-opt: {{frame-opt:dark}}; --pr-frame-other: {{frame-other:dark}}; } }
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
  .pr-diagram .pr-toggle { fill: var(--pr-muted); font-size: 10px; }
  .pr-diagram .pr-toggle-closed { display: none; }
  .pr-diagram .pr-collapsed .pr-toggle-open { display: none; }
  .pr-diagram .pr-collapsed .pr-toggle-closed { display: inline; }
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

// viewer/scene.html: where each value of the page goes; the values are the theme's.
const char* const ViewerVariables::kStylesheet = R"CSS(:root{
  --bg:{{bg}};--panel:{{panel}};--fg:{{fg}};--muted:{{muted}};--line:{{line}};--soft:{{soft}};
  --accent:{{accent}};--accent-soft:{{accent-soft}};--req:{{req}};--req-soft:{{req-soft}};
  --priv:{{priv}};--pkg:{{pkg}};--mod:{{mod}};--ifc:{{ifc}};
  --k-class:{{k-class}};--k-function:{{k-function}};--k-dataclass:{{k-dataclass}};--k-enum:{{k-enum}};--k-interface:{{k-interface}};--k-abstract:{{k-abstract}};--ok:{{ok}};--warn:{{warn}};--bad:{{bad}};
  --r-owns:{{r-owns}};--r-agg:{{r-agg}};--r-uses:{{r-uses}};--r-calls:{{r-calls}};
  --you:{{you}};--shadow:{{shadow}};--shadow-pop:{{shadow-pop}};--shadow-soft:{{shadow-soft}};
  --mono:ui-monospace,"JetBrains Mono","SFMono-Regular",Menlo,Consolas,monospace;
  --sans:"Inter",system-ui,-apple-system,"Segoe UI",sans-serif;
}
@media (prefers-color-scheme:dark){:root{
  --bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--soft:{{soft:dark}};
  --accent:{{accent:dark}};--accent-soft:{{accent-soft:dark}};--req:{{req:dark}};--req-soft:{{req-soft:dark}};
  --priv:{{priv:dark}};--pkg:{{pkg:dark}};--mod:{{mod:dark}};--ifc:{{ifc:dark}};
  --k-class:{{k-class:dark}};--k-function:{{k-function:dark}};--k-dataclass:{{k-dataclass:dark}};--k-enum:{{k-enum:dark}};--k-interface:{{k-interface:dark}};--k-abstract:{{k-abstract:dark}};--ok:{{ok:dark}};--warn:{{warn:dark}};--bad:{{bad:dark}};
  --r-owns:{{r-owns:dark}};--r-agg:{{r-agg:dark}};--r-uses:{{r-uses:dark}};--r-calls:{{r-calls:dark}};}}
)CSS";

// viewer/themes/night.css: where each value of the page goes; the values are the theme's.
const char* const ViewerNightVariables::kStylesheet = R"CSS(:root {
  --bg: {{bg}};          /* the canvas */
  --panel: {{panel}};       /* boxes, cards, buttons */
  --fg: {{fg}};          /* text and outlines */
  --muted: {{muted}};       /* secondary text */
  --line: {{line}};        /* thin rules */
  --soft: {{soft}};        /* hover */
  --accent: {{accent}};      /* selection, interfaces, the viewport in the minimap */
  --accent-soft: {{accent-soft}};
  --req: {{req}};         /* requirement chips */
  --req-soft: {{req-soft}};
  --priv: {{priv}};        /* private members */
  --pkg: {{pkg}};         /* a package */
  --mod: {{mod}};         /* a module */
  --ifc: {{ifc}};         /* an interface */
  --k-class: {{k-class}};     /* the stripe of each kind */
  --k-function: {{k-function}};
  --k-dataclass: {{k-dataclass}};
  --k-enum: {{k-enum}};
  --k-interface: {{k-interface}};
  --k-abstract: {{k-abstract}};
  --r-owns: {{r-owns}};      /* what a touched box composes, aggregates, calls and uses */
  --r-agg: {{r-agg}};
  --r-uses: {{r-uses}};
  --r-calls: {{r-calls}};
  --ok: {{ok}};          /* linked to a requirement */
  --warn: {{warn}};        /* linked to none */
  --bad: {{bad}};         /* what breaks a rule, in the logic perspective */
  --you: {{you}};         /* what the reader wrote, in a note */
  --shadow: {{shadow}};       /* under a card */
  --shadow-pop: {{shadow-pop}};    /* under a popup */
  --shadow-soft: {{shadow-soft}};  /* under a caption */
  --mono: ui-monospace, "JetBrains Mono", Menlo, Consolas, monospace;
  --sans: "Inter", system-ui, -apple-system, "Segoe UI", sans-serif;
}
)CSS";

// python/driftspec/live_page.py: where each value of the page goes; the values are the theme's.
const char* const LivePageVariables::kStylesheet =
    R"CSS(:root{--bg:{{bg}};--panel:{{panel}};--fg:{{fg}};--muted:{{muted}};--line:{{line}};--accent:{{accent}};--ok:{{ok}};--err:{{err}};--warn:{{warn}};--info:{{info}};--sel:{{sel}};--on-sel:{{on-sel}};
 font-family:system-ui,"Segoe UI",sans-serif;font-size:13px;color-scheme:light}
@media (prefers-color-scheme:dark){:root{--bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--accent:{{accent:dark}};--ok:{{ok:dark}};--err:{{err:dark}};--warn:{{warn:dark}};--info:{{info:dark}};--sel:{{sel:dark}};color-scheme:dark}}
)CSS";

// playground/web/index.html: where each value of the page goes; the values are the theme's.
const char* const PlaygroundVariables::kStylesheet = R"CSS(:root {
  --page: {{page:dark}}; --bg: {{bg:dark}}; --panel: {{panel:dark}}; --raised: {{raised:dark}}; --line: {{line:dark}};
  --rule: {{rule:dark}}; --fg: {{fg:dark}}; --muted: {{muted:dark}}; --faint: {{faint:dark}}; --soft: {{soft:dark}};
  --accent: {{accent:dark}};
  --c-req: {{c-req:dark}}; --c-cst: {{c-cst:dark}}; --c-rule: {{c-rule:dark}}; --c-seq: {{c-seq:dark}}; --c-state: {{c-state:dark}}; --c-fail: {{c-fail:dark}};
  --k-class: {{k-class:dark}}; --k-interface: {{k-interface:dark}}; --k-dataclass: {{k-dataclass:dark}}; --k-enum: {{k-enum:dark}}; --k-function: {{k-function:dark}}; --k-abstract: {{k-abstract:dark}};
  --s-fn: {{s-fn:dark}}; --s-pn: {{s-pn:dark}}; --s-ty: {{s-ty:dark}}; --s-kw: {{s-kw:dark}}; --s-str: {{s-str:dark}};
  --v-pub: {{v-pub:dark}}; --v-prot: {{v-prot:dark}}; --v-priv: {{v-priv:dark}};
  --r-inherits: {{r-inherits:dark}}; --r-has: {{r-has:dark}}; --r-refers: {{r-refers:dark}}; --r-uses: {{r-uses:dark}};
  --err: var(--c-fail); --warn: var(--c-rule); --info: var(--c-seq);
  --kw: var(--s-kw); --ty: var(--s-ty); --id: var(--c-req); --com: var(--faint); --str: var(--s-str);
  --mono: ui-monospace, "JetBrains Mono", "Cascadia Code", Menlo, Consolas, monospace;
  --sans: system-ui, -apple-system, "Segoe UI", sans-serif;
  --brand: {{brand:dark}}; --on-brand: {{on-brand:dark}}; --figtree: "Figtree", system-ui, -apple-system, "Segoe UI", sans-serif;
  --coach: {{coach:dark}}; --on-coach: {{on-coach:dark}}; --shadow-card: {{shadow-card:dark}}; --shadow-float: {{shadow-float:dark}}; --eye: {{eye:dark}}; --pupil: {{pupil:dark}};
  color-scheme: dark;
}
:root[data-theme="light"] {
  --page: {{page}}; --bg: {{bg}}; --panel: {{panel}}; --raised: {{raised}}; --line: {{line}};
  --rule: {{rule}}; --fg: {{fg}}; --muted: {{muted}}; --faint: {{faint}}; --soft: {{soft}};
  --accent: {{accent}};
  --c-req: {{c-req}}; --c-cst: {{c-cst}}; --c-rule: {{c-rule}}; --c-seq: {{c-seq}}; --c-state: {{c-state}}; --c-fail: {{c-fail}};
  --k-class: {{k-class}}; --k-interface: {{k-interface}}; --k-dataclass: {{k-dataclass}}; --k-enum: {{k-enum}}; --k-function: {{k-function}}; --k-abstract: {{k-abstract}};
  --s-fn: {{s-fn}}; --s-pn: {{s-pn}}; --s-ty: {{s-ty}}; --s-kw: {{s-kw}}; --s-str: {{s-str}};
  --v-pub: {{v-pub}}; --v-prot: {{v-prot}}; --v-priv: {{v-priv}};
  --r-inherits: {{r-inherits}}; --r-has: {{r-has}}; --r-refers: {{r-refers}}; --r-uses: {{r-uses}};
  --brand: {{brand}}; --on-brand: {{on-brand}};
  --coach: {{coach}}; --on-coach: {{on-coach}}; --shadow-card: {{shadow-card}};
  color-scheme: light;
}
)CSS";

// tools/design_page.py: where each value of the page goes; the values are the theme's.
const char* const DesignPageVariables::kStylesheet = R"CSS(:root {
  --bg: {{bg}}; --panel: {{panel}}; --ink: {{ink}}; --muted: {{muted}}; --rule: {{rule}};
  --accent: {{accent}}; --accent-soft: {{accent-soft}}; --mark: {{mark}}; --warn: {{warn}};
  --kw: {{kw}}; --ty: {{ty}}; --id: {{id}}; --cm: {{cm}}; --st: {{st}}; --ar: {{ar}};
  --sans: "IBM Plex Sans", "Segoe UI", system-ui, sans-serif;
  --mono: "JetBrains Mono", "Cascadia Code", ui-monospace, Menlo, Consolas, monospace;
}
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) {
  --bg: {{bg:dark}}; --panel: {{panel:dark}}; --ink: {{ink:dark}}; --muted: {{muted:dark}}; --rule: {{rule:dark}};
  --accent: {{accent:dark}}; --accent-soft: {{accent-soft:dark}}; --mark: {{mark:dark}}; --warn: {{warn:dark}};
  --kw: {{kw:dark}}; --ty: {{ty:dark}}; --id: {{id:dark}}; --cm: {{cm:dark}}; --st: {{st:dark}}; --ar: {{ar:dark}}; color-scheme: dark } }
:root[data-theme="dark"] {
  --bg: {{bg:dark}}; --panel: {{panel:dark}}; --ink: {{ink:dark}}; --muted: {{muted:dark}}; --rule: {{rule:dark}};
  --accent: {{accent:dark}}; --accent-soft: {{accent-soft:dark}}; --mark: {{mark:dark}}; --warn: {{warn:dark}};
  --kw: {{kw:dark}}; --ty: {{ty:dark}}; --id: {{id:dark}}; --cm: {{cm:dark}}; --st: {{st:dark}}; --ar: {{ar:dark}}; color-scheme: dark }
)CSS";

// the drawing's stylesheet is the language's, handed to the theme in its palette (driftcore L8)
std::string SvgStyleSheet::write(const Theme& theme) const { return theme.filled(theme.drawingStyleSheet(), theme.tokens()); }

std::string SequenceStyleSheet::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.tokens()); }

std::string ViewerVariables::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.page("viewer")); }

std::string ViewerNightVariables::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.page("viewer-night")); }

std::string LivePageVariables::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.page("live")); }

std::string PlaygroundVariables::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.page("playground")); }

std::string DesignPageVariables::write(const Theme& theme) const { return theme.filled(kStylesheet, theme.page("design-page")); }

std::map<std::string, std::unique_ptr<IThemeWriter>> ThemeWriterFactory::of() {
  std::map<std::string, std::unique_ptr<IThemeWriter>> out;
  out["svg"] = std::make_unique<SvgStyleSheet>();
  out["sequence"] = std::make_unique<SequenceStyleSheet>();
  out["viewer"] = std::make_unique<ViewerVariables>();
  out["viewer-night"] = std::make_unique<ViewerNightVariables>();
  out["live"] = std::make_unique<LivePageVariables>();
  out["playground"] = std::make_unique<PlaygroundVariables>();
  out["design-page"] = std::make_unique<DesignPageVariables>();
  return out;
}

}  // namespace theme
}  // namespace core
}  // namespace drift
