#include "drift/core/viewer/ViewerPage.hpp"

#include <string>
#include <vector>

#include "drift/core/viewer/Assets.hpp"
#include "drift/core/viewer/SceneDescription.hpp"

namespace drift {
namespace core {
namespace viewer {

// the viewer as one self-contained page with the scene inside, titled after the workspace
std::string ViewerPage::page(const drift::core::scene::SceneDocument& document, const std::string& title, const std::string& css,
                             const std::vector<std::string>& focus, const std::map<std::string, std::string>& drawings, const std::string& lives,
                             const std::string& delta, bool line, drift::core::emit::ISink& out_sink) const {
  SceneDescription(document, identities_).describe(out_sink);
  const std::string json = drift::core::format::common::Packing::pack(
      out_sink.result());  // base64 holds no quote and no tag: nothing closes the script, nothing to escape
  std::string safe;
  for (const char c : title) safe += c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '&' ? "&amp;" : std::string(1, c);
  std::string out = Assets::page();
  const auto put = [&out](const std::string& mark, const std::string& value) {
    for (size_t at = out.find(mark); at != std::string::npos; at = out.find(mark, at + value.size())) out.replace(at, mark.size(), value);
  };
  std::string style = css;
  for (size_t at = style.find("</"); at != std::string::npos; at = style.find("</", at + 3)) style.replace(at, 2, "<\\/");
  put("/*SCENE*/", json);
  put("/*TITLE*/", safe);
  put("/*CSS*/", style);
  out_sink.beginList();
  for (const auto& id : focus) out_sink.value(id);
  out_sink.endList();
  std::string framed = out_sink.result();
  for (size_t at = framed.find("</"); at != std::string::npos; at = framed.find("</", at + 3)) framed.replace(at, 2, "<\\/");
  put("/*FOCUS*/", framed);
  // the viewer's code travels packed as well: the page carries the scene and the code as two packs
  // and a loader that inflates the code and runs it, so the page stays small as the viewer grows
  // (the scene and the focus stay outside the pack: they are what changes from one page to another)
  const std::string open = "<script>", close = "</script>";
  const std::string mark = "const PACKED='" + json + "';", aim = "const FOCUS=" + framed + ";";
  const size_t from = out.find(open, out.find("<body>")), to = out.rfind(close);  // a reader's stylesheet may hold "<script>"
  if (from == std::string::npos || to == std::string::npos || to < from) return out;
  std::string code = out.substr(from + open.size(), to - from - open.size());
  for (const std::string* cut : {&mark, &aim}) {
    const size_t at = code.find(*cut);
    if (at == std::string::npos) return out;
    code.erase(at, cut->size());
  }
  // the viewer's own styles travel packed too, and go in before the reader's (the theme), which wins
  const std::string styleOpen = "<style>", styleClose = "</style>";
  const size_t styleFrom = out.find(styleOpen), styleTo = out.find(styleClose, styleFrom);
  std::string own;
  if (styleFrom != std::string::npos && styleTo != std::string::npos && styleTo < from) {
    own = out.substr(styleFrom + styleOpen.size(), styleTo - styleFrom - styleOpen.size());
    out.erase(styleFrom, styleTo + styleClose.size() - styleFrom);
  }
  // a page whose scene has a walkthrough carries the mode that plays it, inside the viewer's code, and every
  // diagram drawn as render draws it, packed beside the scene; any other page is written as it was (DS-470)
  std::string drawn;
  if (!document.walkthroughs.empty() && !drawings.empty()) {
    const size_t end = code.rfind("})();");
    // the drawings the mode shows rest and light as everywhere else: the one script, ahead of the mode (DS-491)
    if (end != std::string::npos) code.insert(end, Assets::drawings() + "\n" + Assets::walk() + "\n");
    out_sink.beginRecord();
    for (const auto& d : drawings) out_sink.field(d.first).value(d.second);  // a std::map: in byte order
    out_sink.endRecord();
    drawn = "const DRAWINGS='" + drift::core::format::common::Packing::pack(out_sink.result()) + "';\n";
  }
  // a page given a timeline's box lives carries the global map and the replay, inside the viewer's code, and the lives
  // packed beside the scene; any other page is written as it was (DS-1082)
  if (!lives.empty()) {
    const size_t end = code.rfind("})();");
    if (end != std::string::npos) code.insert(end, Assets::globalmap() + "\n" + Assets::film() + "\n");
    drawn += "const LIVES='" + drift::core::format::common::Packing::pack(lives) + "';\n";
  } else if (line) {  // the Delta tab's squares: the global map, started late with the lives the session gives (DS-1153)
    const size_t end = code.rfind("})();");
    if (end != std::string::npos) code.insert(end, Assets::globalmap() + "\n");
  }
  // a page given what changed carries the delta's mode, after every other mode, and the overlay packed beside the
  // scene (DS-1081); the replay draws through that mode too, so a page given box lives carries it without an overlay;
  // a page given neither is written as it was
  if (!delta.empty() || !lives.empty() || line) {
    const size_t end = code.rfind("})();");
    if (end != std::string::npos) code.insert(end, Assets::delta() + "\n");
  }
  // a page asked to carry the Delta tab carries it last, after the delta's mode it draws through (DS-1153)
  if (line) {
    const size_t end = code.rfind("})();");
    if (end != std::string::npos) code.insert(end, Assets::deltatab() + "\n");
  }
  if (!delta.empty()) drawn += "const DELTA='" + drift::core::format::common::Packing::pack(delta) + "';\n";
  // the page carries the core's placer beside the scene, packed as the scene is, for the viewer to place the scene
  // again when a size rule changes (DS-1349): a second resource of the page, not a file beside it, so the page stays
  // one file. Every scene is placed by the core (DS-1348); a page of several workspaces set apart places none again,
  // as the viewer does not, and goes without it. It is compiled in packed (DS-1351): the page copies it, packing nothing,
  // a resource of its own apart from the viewer's code and the scene, for a tool to bound each on its own
  if (document.specs.size() < 2) drawn += "const PLACER='" + Assets::placerPack() + "';\n";
  const size_t codeFrom = out.find(open, out.find("<body>")), codeTo = out.rfind(close);
  const std::string inflate =
      "const inflate=async p=>new Response(new Blob([Uint8Array.from(atob(p),c=>c.charCodeAt(0))]).stream()"
      ".pipeThrough(new DecompressionStream('deflate'))).text();";
  // dark first (DS-495): the reader's choice the viewer keeps, else a theme the page was written with, else dark, set
  // before anything is drawn; the system's preference only where this does not run
  const std::string theme =
      "(()=>{const r=document.documentElement;let t=null;try{t=localStorage.getItem('ds-viewer-theme');}catch(e){}"
      "r.dataset.theme=t==='light'||t==='dark'?t:(r.dataset.theme==='light'?'light':'dark');})();";
  const std::string loader =
      "\n" + theme + "\n" + mark + "\n" + aim + "\n" + drawn + "const STYLE='" + drift::core::format::common::Packing::pack(own) +
      "';\nconst VIEWER='" + drift::core::format::common::Packing::pack(code) + "';\n(async()=>{try{" + inflate +
      "const st=document.createElement('style');st.textContent=await "
      "inflate(STYLE);document.head.insertBefore(st,document.getElementById('theme'));"
      "const t=await inflate(VIEWER);"
      "const s=document.createElement('script');s.textContent=t;document.body.appendChild(s);}"
      "catch(e){document.body.insertAdjacentHTML('beforeend','<p style=\"padding:20px;font-family:sans-serif\">"
      "This browser cannot inflate the viewer (it lacks DecompressionStream). Open the page in a current one.</p>');}})();\n";
  out.replace(codeFrom + open.size(), codeTo - codeFrom - open.size(), loader);
  return out;
}

ViewerPage::ViewerPage(const drift::core::scene::IIdentities& identities) : identities_(identities) {}

// a page as an iframe that carries it whole (srcdoc), to paste into any HTML document
std::string ViewerPage::frame(const std::string& page, const std::string& title, int height) {
  const auto attribute = [](const std::string& text) {
    std::string out;
    out.reserve(text.size() + text.size() / 8);
    for (const char c : text) out += c == '&' ? "&amp;" : c == '"' ? "&quot;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : std::string(1, c);
    return out;
  };
  return "<iframe title=\"" + attribute(title) + " \u00b7 DriftSpec\" style=\"width:100%;height:" + std::to_string(height) +
         "px;border:0;border-radius:8px\" loading=\"lazy\" allowfullscreen srcdoc=\"" + attribute(page) + "\"></iframe>\n";
}

std::string ViewerPage::name() const { return "html"; }

std::string ViewerPage::write(const drift::core::scene::SceneDocument& document, const drift::core::format::FormatOptions& options,
                              drift::core::emit::ISink& out_sink) const {
  const std::string written = page(document, options.title, options.css, options.focus, options.drawings, options.lives,
                                   options.delta, options.line, out_sink);
  return options.embed ? frame(written, options.title, options.height) : written;
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
