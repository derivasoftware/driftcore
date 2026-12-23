// @verifies VER-00401-1
#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A language's notation names the CSS classes its nodes carry, so its own stylesheet colours them (DS-562, found by
/// driftcause M13b, DS-559, whose causa stylesheet colours pr-role-<role> and pr-node).
class TestNotationClasses : public ::testing::Test {
 protected:
  static drift::core::render::IrDocument graph() {
    return drift::core::render::IrDocument::parse(R"J({"ir": 1, "title": "g",
      "nodes": [{"id": "x", "kind": "node", "label": "x", "classifier": "exposure"},
                {"id": "u", "kind": "latent", "label": "u", "classifier": "confounder"}],
      "edges": [{"from": "u", "to": "x", "kind": "directed"}]})J");
  }
  /// The class attribute of the node `id` in an SVG.
  static std::string classesOf(const std::string& svg, const std::string& id) {
    const auto at = svg.find("data-id=\"" + id + "\" class=\"");
    if (at == std::string::npos) return "";
    const auto start = svg.find("class=\"", at) + 7;
    return svg.substr(start, svg.find('"', start) - start);
  }
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
};

TEST_F(TestNotationClasses, ANodeCarriesTheClassesItsNotationNames) {
  drift::core::render::Notation notation;
  notation.shape("node", drift::core::render::Notation::Shape::capsule)
      .shape("latent", drift::core::render::Notation::Shape::capsule)
      .kindClasses("latent", "pr-node pr-latent")
      .classifierPrefix("pr-role-");
  const std::string svg = drift::core::render::Svg(theme_, notation).render(graph());
  EXPECT_EQ(classesOf(svg, "x"), "pr-node pr-box pr-role-exposure");
  EXPECT_EQ(classesOf(svg, "u"), "pr-node pr-latent pr-box pr-role-confounder");
  EXPECT_EQ(svg.find("pr-classifier-"), std::string::npos);
}

TEST_F(TestNotationClasses, ANotationThatNamesNoneDrawsDriftcoresClasses) {
  drift::core::render::Notation notation;
  notation.shape("node", drift::core::render::Notation::Shape::capsule).shape("latent", drift::core::render::Notation::Shape::capsule);
  const std::string svg = drift::core::render::Svg(theme_, notation).render(graph());
  EXPECT_EQ(classesOf(svg, "x"), "pr-node pr-box pr-classifier-exposure");
  EXPECT_EQ(classesOf(svg, "u"), "pr-latent pr-box pr-classifier-confounder");
}

}  // namespace
