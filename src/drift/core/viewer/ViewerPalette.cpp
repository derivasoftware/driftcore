#include "drift/core/viewer/ViewerPalette.hpp"

#include <utility>

namespace drift {
namespace core {
namespace viewer {

using drift::core::theme::Token;

// viewer/scene.html: where each value of the page goes; the values are the theme's.
const char* const ViewerPalette::kViewer = R"CSS(:root{
  --bg:{{bg}};--panel:{{panel}};--fg:{{fg}};--muted:{{muted}};--line:{{line}};--soft:{{soft}};
  --accent:{{accent}};--accent-soft:{{accent-soft}};--req:{{req}};--req-soft:{{req-soft}};
  --priv:{{priv}};--pkg:{{pkg}};--mod:{{mod}};--ifc:{{ifc}};
  --hue-1:{{hue-1}};--hue-2:{{hue-2}};--hue-3:{{hue-3}};--hue-4:{{hue-4}};--hue-5:{{hue-5}};--hue-6:{{hue-6}};--hue-7:{{hue-7}};--hue-8:{{hue-8}};
  --role-type:{{role-type}};--role-contract:{{role-contract}};--role-value:{{role-value}};--role-function:{{role-function}};--ok:{{ok}};--warn:{{warn}};--bad:{{bad}};
  --r-owns:{{r-owns}};--r-agg:{{r-agg}};--r-uses:{{r-uses}};--r-calls:{{r-calls}};
--light-owns:{{light-owns}};--light-refs:{{light-refs}};--light-shares:{{light-shares}};--light-uses:{{light-uses}};--light-consumes:{{light-consumes}};--light-calls:{{light-calls}};
  --rule:{{rule}};--r-inherits:{{r-inherits}};--r-has:{{r-has}};--r-refers:{{r-refers}};--v-pub:{{v-pub}};--v-prot:{{v-prot}};--v-priv:{{v-priv}};--s-ty:{{s-ty}};--s-pn:{{s-pn}};
  --you:{{you}};--shadow:{{shadow}};--shadow-pop:{{shadow-pop}};--shadow-soft:{{shadow-soft}};
  --mono:"JetBrains Mono",ui-monospace,"SFMono-Regular",Menlo,Consolas,monospace;
  --sans:"Figtree",system-ui,-apple-system,"Segoe UI",sans-serif;
}
@media (prefers-color-scheme:dark){:root:where(:not([data-theme="light"])){
  --bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--soft:{{soft:dark}};
  --accent:{{accent:dark}};--accent-soft:{{accent-soft:dark}};--req:{{req:dark}};--req-soft:{{req-soft:dark}};
  --priv:{{priv:dark}};--pkg:{{pkg:dark}};--mod:{{mod:dark}};--ifc:{{ifc:dark}};
  --hue-1:{{hue-1:dark}};--hue-2:{{hue-2:dark}};--hue-3:{{hue-3:dark}};--hue-4:{{hue-4:dark}};--hue-5:{{hue-5:dark}};--hue-6:{{hue-6:dark}};--hue-7:{{hue-7:dark}};--hue-8:{{hue-8:dark}};
  --role-type:{{role-type:dark}};--role-contract:{{role-contract:dark}};--role-value:{{role-value:dark}};--role-function:{{role-function:dark}};--ok:{{ok:dark}};--warn:{{warn:dark}};--bad:{{bad:dark}};
  --r-owns:{{r-owns:dark}};--r-agg:{{r-agg:dark}};--r-uses:{{r-uses:dark}};--r-calls:{{r-calls:dark}};
--light-owns:{{light-owns:dark}};--light-refs:{{light-refs:dark}};--light-shares:{{light-shares:dark}};--light-uses:{{light-uses:dark}};--light-consumes:{{light-consumes:dark}};--light-calls:{{light-calls:dark}};
  --rule:{{rule:dark}};--r-inherits:{{r-inherits:dark}};--r-has:{{r-has:dark}};--r-refers:{{r-refers:dark}};--v-pub:{{v-pub:dark}};--v-prot:{{v-prot:dark}};--v-priv:{{v-priv:dark}};--s-ty:{{s-ty:dark}};--s-pn:{{s-pn:dark}};
  --you:{{you:dark}};}}
:root:where([data-theme="dark"]){
  --bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--soft:{{soft:dark}};
  --accent:{{accent:dark}};--accent-soft:{{accent-soft:dark}};--req:{{req:dark}};--req-soft:{{req-soft:dark}};
  --priv:{{priv:dark}};--pkg:{{pkg:dark}};--mod:{{mod:dark}};--ifc:{{ifc:dark}};
  --hue-1:{{hue-1:dark}};--hue-2:{{hue-2:dark}};--hue-3:{{hue-3:dark}};--hue-4:{{hue-4:dark}};--hue-5:{{hue-5:dark}};--hue-6:{{hue-6:dark}};--hue-7:{{hue-7:dark}};--hue-8:{{hue-8:dark}};
  --role-type:{{role-type:dark}};--role-contract:{{role-contract:dark}};--role-value:{{role-value:dark}};--role-function:{{role-function:dark}};--ok:{{ok:dark}};--warn:{{warn:dark}};--bad:{{bad:dark}};
  --r-owns:{{r-owns:dark}};--r-agg:{{r-agg:dark}};--r-uses:{{r-uses:dark}};--r-calls:{{r-calls:dark}};
--light-owns:{{light-owns:dark}};--light-refs:{{light-refs:dark}};--light-shares:{{light-shares:dark}};--light-uses:{{light-uses:dark}};--light-consumes:{{light-consumes:dark}};--light-calls:{{light-calls:dark}};
  --rule:{{rule:dark}};--r-inherits:{{r-inherits:dark}};--r-has:{{r-has:dark}};--r-refers:{{r-refers:dark}};--v-pub:{{v-pub:dark}};--v-prot:{{v-prot:dark}};--v-priv:{{v-priv:dark}};--s-ty:{{s-ty:dark}};--s-pn:{{s-pn:dark}};
  --you:{{you:dark}};}
)CSS";

// viewer/themes/night.css: where each value of the page goes; the values are the theme's.
const char* const ViewerPalette::kViewerNight = R"CSS(:root {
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
  --hue-1: {{hue-1}};     /* a neutral series a tool's layer gives its kinds (DS-1337) */
  --hue-2: {{hue-2}};
  --hue-3: {{hue-3}};
  --hue-4: {{hue-4}};
  --hue-5: {{hue-5}};
  --hue-6: {{hue-6}};
  --hue-7: {{hue-7}};
  --hue-8: {{hue-8}};
  --role-type: {{role-type}};   /* the stripe of each role, the core's layer's: a kind no layer styles */
  --role-contract: {{role-contract}};
  --role-value: {{role-value}};
  --role-function: {{role-function}};
  --r-owns: {{r-owns}};      /* what a touched box composes, aggregates, calls and uses */
  --r-agg: {{r-agg}};
  --r-uses: {{r-uses}};
  --r-calls: {{r-calls}};
  --light-owns: {{light-owns}};  /* what a touched box's relations light up in, one for each kind (DS-1337) */
  --light-refs: {{light-refs}};
  --light-shares: {{light-shares}};
  --light-uses: {{light-uses}};
  --light-consumes: {{light-consumes}};
  --light-calls: {{light-calls}};
  --ok: {{ok}};          /* linked to a requirement */
  --warn: {{warn}};        /* linked to none */
  --bad: {{bad}};         /* what breaks a rule, in the logic perspective */
  --rule: {{rule}};        /* a box's outline and the relations (DS-495) */
  --r-inherits: {{r-inherits}};  /* a drawing's relation, lit: what derives (DS-493) */
  --r-has: {{r-has}};       /* a drawing's relation, lit: what holds */
  --r-refers: {{r-refers}};    /* a drawing's relation, lit: what refers */
  --v-pub: {{v-pub}};       /* a public member's dot */
  --v-prot: {{v-prot}};      /* a protected member's dot */
  --v-priv: {{v-priv}};      /* a private member's dot */
  --s-ty: {{s-ty}};        /* a member's type */
  --s-pn: {{s-pn}};        /* a parameter's name */
  --you: {{you}};         /* what the reader wrote, in a note */
  --shadow: {{shadow}};       /* under a card */
  --shadow-pop: {{shadow-pop}};    /* under a popup */
  --shadow-soft: {{shadow-soft}};  /* under a caption */
  --mono: ui-monospace, "JetBrains Mono", Menlo, Consolas, monospace;
  --sans: "Inter", system-ui, -apple-system, "Segoe UI", sans-serif;
}
)CSS";

// python/drift_core/live/live_page.py: where each value of the page goes; the values are the theme's.
const char* const ViewerPalette::kLivePage =
    R"CSS(:root{--bg:{{bg}};--panel:{{panel}};--fg:{{fg}};--muted:{{muted}};--line:{{line}};--soft:{{soft}};--accent:{{accent}};--ok:{{ok}};--err:{{err}};--warn:{{warn}};--info:{{info}};--sel:{{sel}};--on-sel:{{on-sel}};--agent:{{agent}};
 font-family:"Figtree",system-ui,"Segoe UI",sans-serif;font-size:13px;color-scheme:light}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--soft:{{soft:dark}};--accent:{{accent:dark}};--ok:{{ok:dark}};--err:{{err:dark}};--warn:{{warn:dark}};--info:{{info:dark}};--sel:{{sel:dark}};--on-sel:{{on-sel:dark}};--agent:{{agent:dark}};color-scheme:dark}}
:root[data-theme="dark"]{--bg:{{bg:dark}};--panel:{{panel:dark}};--fg:{{fg:dark}};--muted:{{muted:dark}};--line:{{line:dark}};--soft:{{soft:dark}};--accent:{{accent:dark}};--ok:{{ok:dark}};--err:{{err:dark}};--warn:{{warn:dark}};--info:{{info:dark}};--sel:{{sel:dark}};--on-sel:{{on-sel:dark}};--agent:{{agent:dark}};color-scheme:dark}
)CSS";


// ---- the values: each page's tokens, light and dark ("" when the dark page takes the light value)
std::map<std::string, std::vector<Token>> ViewerPalette::pages() {
  return {
      {"viewer",
       {
           {"bg", "#eeeeee", "#171717"},
           {"panel", "#ffffff", "#202020"},
           {"fg", "#1d1d1d", "#e9e9e9"},
           {"muted", "#6a6a6a", "#929292"},
           {"line", "#dcdcdc", "#333333"},
           {"soft", "#f2f2f2", "#2a2a2a"},
           {"accent", "#6B3FB8", "#B79CF0"},
           {"accent-soft", "#e4dcf2", "#3b3645"},
           {"req", "#168a4d", "#4fd08a"},
           {"req-soft", "#dcede4", "#273a30"},
           {"priv", "#9e9e9e", "#676767"},
           {"pkg", "#f6f6f6", "#1b1b1b"},
           {"mod", "#fbfbfb", "#1e1e1e"},
           {"ifc", "#ffffff", "#202020"},
           {"hue-1", "#4f46e5", "#a5b4fc"},
           {"hue-2", "#be185d", "#f9a8d4"},
           {"hue-3", "#b45309", "#fcd34d"},
           {"hue-4", "#047857", "#6ee7b7"},
           {"hue-5", "#475569", "#cbd5e1"},
           {"hue-6", "#7c3aed", "#c4b5fd"},
           {"hue-7", "#0369a1", "#7dd3fc"},
           {"hue-8", "#a16207", "#fde047"},
           {"role-type", "#6a6a6a", "#929292"},
           {"role-contract", "#6a6a6a", "#929292"},
           {"role-value", "#6a6a6a", "#929292"},
           {"role-function", "#6a6a6a", "#929292"},
           {"ok", "#168a4d", "#4fd08a"},
           {"warn", "#a47a00", "#f0cd3c"},
           {"bad", "#d1343f", "#f0616d"},
           {"r-owns", "#9a6b00", "#ffd166"},
           {"r-agg", "#0f766e", "#6fd6c4"},
           {"r-uses", "#1d5fbf", "#8fbcff"},
           {"r-calls", "#cf4a14", "#ff8552"},
           {"light-owns", "#9a6b00", "#ffd166"},
           {"light-refs", "#0f766e", "#6fd6c4"},
           {"light-shares", "#0f766e", "#6fd6c4"},
           {"light-uses", "#1d5fbf", "#8fbcff"},
           {"light-consumes", "#1d5fbf", "#8fbcff"},
           {"light-calls", "#cf4a14", "#ff8552"},
           {"rule", "#9a9a9a", "#5a5a5a"},
           {"r-inherits", "#6b46c1", "#c9a8ff"},
           {"r-has", "#9a6b00", "#ffd166"},
           {"r-refers", "#0f766e", "#6fd6c4"},
           {"v-pub", "#1e8e3e", "#56c271"},
           {"v-prot", "#a67c00", "#e6c84a"},
           {"v-priv", "#d1343f", "#f0616d"},
           {"s-ty", "#267f99", "#4ec9b0"},
           {"s-pn", "#001080", "#9cdcfe"},
           {"you", "#6B3FB8", "#B79CF0"},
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
           {"hue-1", "#a5b4fc", ""},
           {"hue-2", "#f9a8d4", ""},
           {"hue-3", "#fcd34d", ""},
           {"hue-4", "#6ee7b7", ""},
           {"hue-5", "#cbd5e1", ""},
           {"hue-6", "#c4b5fd", ""},
           {"hue-7", "#7dd3fc", ""},
           {"hue-8", "#fde047", ""},
           {"role-type", "#8b949e", ""},
           {"role-contract", "#8b949e", ""},
           {"role-value", "#8b949e", ""},
           {"role-function", "#8b949e", ""},
           {"r-owns", "#f778ba", ""},
           {"r-agg", "#39c5cf", ""},
           {"r-uses", "#a5b4fc", ""},
           {"r-calls", "#ff7b72", ""},
           {"light-owns", "#f778ba", ""},
           {"light-refs", "#39c5cf", ""},
           {"light-shares", "#39c5cf", ""},
           {"light-uses", "#a5b4fc", ""},
           {"light-consumes", "#a5b4fc", ""},
           {"light-calls", "#ff7b72", ""},
           {"ok", "#3fb950", ""},
           {"warn", "#f0883e", ""},
           {"bad", "#ff7b72", ""},
           {"rule", "#6e7681", ""},
           {"r-inherits", "#d2a8ff", ""},
           {"r-has", "#e3b341", ""},
           {"r-refers", "#39c5cf", ""},
           {"v-pub", "#3fb950", ""},
           {"v-prot", "#d29922", ""},
           {"v-priv", "#ff7b72", ""},
           {"s-ty", "#4ec9b0", ""},
           {"s-pn", "#9cdcfe", ""},
           {"you", "#2f62c9", ""},
           {"shadow", "rgba(0,0,0,.18)", ""},
           {"shadow-pop", "rgba(0,0,0,.2)", ""},
           {"shadow-soft", "rgba(0,0,0,.12)", ""},
       }},
      {"live",   // the viewer's greys, its accent the live page's own (DS-1162)
       {
           {"bg", "#eeeeee", "#171717"},
           {"panel", "#ffffff", "#202020"},
           {"fg", "#1d1d1d", "#e9e9e9"},
           {"muted", "#6a6a6a", "#929292"},
           {"line", "#dcdcdc", "#333333"},
           {"soft", "#f2f2f2", "#2a2a2a"},
           {"accent", "#cf4a14", "#ff8552"},
           {"ok", "#168a4d", "#4fd08a"},
           {"err", "#d1343f", "#f0616d"},
           {"warn", "#a47a00", "#f0cd3c"},
           {"info", "#1d5fbf", "#8fbcff"},
           {"sel", "#6B3FB8", "#B79CF0"},
           {"on-sel", "#fff", "#171717"},
           {"agent", "#4a4a4a", "#d4d4d4"},
       }},
  };
}

std::map<std::string, std::string> ViewerPalette::styleSheets() {
  return {{"viewer", kViewer}, {"viewer-night", kViewerNight}, {"live", kLivePage}};
}

drift::core::theme::Palette ViewerPalette::palette() {
  const drift::core::theme::Palette plain = drift::core::theme::Palette::plain();
  return drift::core::theme::Palette(plain.tokens(), pages(), plain.drawingStyleSheet(), plain.badges(), plain.abstractBadge(),
                                     plain.abstractKinds(), styleSheets());
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
