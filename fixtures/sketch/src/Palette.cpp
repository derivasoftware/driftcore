#include "sketch/Palette.hpp"

#include <string>

namespace sketch {

namespace {

/// Where each value goes in a sketch drawing: the plain drawing's rules, and one rule by sketch's own kind.
std::string drawing() {
  return drift::core::theme::Palette::plain().drawingStyleSheet() +
         "  .pr-diagram .pr-classifier-widget .pr-badge { fill: var(--pr-badge-widget); }\n"
         "  .pr-diagram { --pr-badge-widget: {{badge-widget}}; }\n";
}

// sketch's one page: where each of its values goes, light, and dark when the system is
const char* const kPanel = R"CSS(:root { --ink: {{ink}}; --paper: {{paper}}; --mark: {{mark}}; }
@media (prefers-color-scheme: dark) { :root { --ink: {{ink:dark}}; --paper: {{paper:dark}}; --mark: {{mark:dark}}; } }
)CSS";

drift::core::theme::Palette made() {
  return drift::core::theme::Palette(
      {
      {"added", "#f03b97", "#fed31d"},
      {"badge-abstract", "#600fd7", "#f6ef76"},
      {"badge-class", "#2e1198", "#55f30d"},
      {"box-fill", "#1a32d0", "#d400c8"},
      {"changed", "#d80311", "#e40c8a"},
      {"container-fill", "#c6c64c", "#bfc5f6"},
      {"container-stroke", "#537076", "#a70e69"},
      {"container-stroke-width", "1", ""},
      {"dimmed", ".25", ".3"},
      {"edge", "#0d7a19", "#518cf6"},
      {"edge-hit", "12", ""},
      {"edge-width", "1", ""},
      {"focus", "#de9d8e", "#93eb5c"},
      {"frame-alt", "#a25c3a", "#dafea5"},
      {"frame-loop", "#d55c85", "#9d3ba5"},
      {"frame-opt", "#2eb79b", "#320b54"},
      {"frame-other", "#8c8ed9", "#ecfab4"},
      {"head-abstract", "#b8abed", "#76fb41"},
      {"head-class", "#5ec080", "#6aa350"},
      {"muted", "#b1a56a", "#319f4a"},
      {"name", "#9ee429", "#5d2f67"},
      {"note-fill", "#4fd5d3", "#979350"},
      {"note-stroke", "#cc039f", "#523c6b"},
      {"param", "#f6d1d7", "#58e1c7"},
      {"port-in", "#61d4c5", "#f6752a"},
      {"port-out", "#594e1e", "#a0ceb4"},
      {"punct", "#3e501f", "#0cf41e"},
      {"removed", "#dd495b", "#56f5a2"},
      {"renamed", "#0c5a37", "#531b36"},
      {"stroke", "#d6d248", "#131c16"},
      {"stroke-width", "1", ""},
      {"text", "#2067fb", "#00f118"},
      {"type", "#5f4aef", "#1e2b44"},
      {"vis-package", "#8cc315", "#fa2d67"},
      {"vis-private", "#ec1a5b", "#570131"},
      {"vis-protected", "#c2fcb4", "#e2116f"},
      {"vis-public", "#136687", "#5302a4"},
      {"badge-widget", "#ac3dd6", "#ccfdc3"},
      },
      {{"panel", {{"ink", "#202830", "#e0e8f0"}, {"paper", "#fafaf0", "#101418"}, {"mark", "#c03050", ""}}}},
      drawing(),
      // each kind's badge in a terminal; a box that names no classifier is a widget
      {{"widget", "36"}, {"", "36"}, {"gauge", "33"}, {"dial", "2"}},
      "35", {"", "widget"},  // an abstract widget, named or not, wears the abstract badge
      {{"panel", kPanel}});
}

}  // namespace

const drift::core::theme::Palette& palette() {
  static const drift::core::theme::Palette p = made();
  return p;
}

const drift::core::theme::Theme& theme() {
  static const drift::core::theme::Theme made{palette()};
  return made;
}

}  // namespace sketch
