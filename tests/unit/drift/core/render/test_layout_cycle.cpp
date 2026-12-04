#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

using drift::core::render::IrDocument;

/// Boxes that hold each other have no place in a drawing (REQ-00842-1): both drawings refuse them and say which box.
TEST(TestLayoutCycle, BoxesThatHoldEachOtherAreRefused) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const drift::core::render::Svg svg(theme, sketch::notation());
  const drift::core::render::Text text(theme, sketch::notation());
  const auto said = [](const auto& draw) -> std::string {
    try {
      (void)draw();
    } catch (const std::invalid_argument& e) {
      return e.what();
    }
    return "";
  };
  const IrDocument cycle = IrDocument::parse(
      R"({"nodes":[{"id":"a","kind":"container","label":"A","parent":"b"},{"id":"b","kind":"container","label":"B","parent":"a"}]})");
  EXPECT_EQ(said([&] { return svg.render(cycle); }), "the box \"a\" is inside itself, through its parents");
  EXPECT_EQ(said([&] { return text.render(cycle, false); }), "the box \"a\" is inside itself, through its parents");
  // a box that names itself, or a parent the document lacks, is drawn at the top, as before
  const IrDocument alone = IrDocument::parse(
      R"({"nodes":[{"id":"a","kind":"box","label":"A","parent":"a"},{"id":"b","kind":"box","label":"B","parent":"none"}]})");
  EXPECT_EQ(said([&] { return svg.render(alone); }), "");
}

}  // namespace
