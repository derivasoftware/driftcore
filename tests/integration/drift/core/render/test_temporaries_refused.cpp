// @verifies VER-00890-1
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/TreeReader.hpp"
#include "drift/core/render/BoxesSvgComposer.hpp"
#include "drift/core/render/BoxesTextComposer.hpp"
#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/SequenceComposer.hpp"
#include "drift/core/render/SequenceProjection.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

namespace render = drift::core::render;
using drift::core::theme::Theme;

/// Whether ComposerFactory::of takes a notation of the value category N (a temporary when N is not a reference).
template <typename N, typename = void>
struct FactoryTakes : std::false_type {};
template <typename N>
struct FactoryTakes<N, std::void_t<decltype(render::ComposerFactory::of(std::string(), std::string(),
                                                                         std::declval<const render::Metrics&>(), std::declval<N>()))>>
    : std::true_type {};

}  // namespace

/// An object that keeps a reference to what it is made from refuses a temporary where it is written (DCD-12, DS-864).
/// `Svg svg(theme, Notation())` compiled, and drawing with it read the notation after it ended (stack-use-after-scope
/// under ASan). Each check below was true before: the misuse compiled.
TEST(TestTemporariesRefused, WhatKeepsAReferenceRefusesATemporary) {
  EXPECT_FALSE((std::is_constructible_v<render::Svg, const Theme&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::Text, const Theme&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::Layout, const render::Metrics&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::BoxesSvgComposer, const render::Metrics&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::BoxesTextComposer, const render::Metrics&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::SequenceComposer, const render::Metrics&, render::Notation>));
  EXPECT_FALSE((std::is_constructible_v<render::SequenceProjection, render::IrDocument, const render::Notation&>));
  EXPECT_FALSE(FactoryTakes<render::Notation>::value);
}

/// What its caller holds is still taken, so every caller in driftcore, driftspec and driftcause builds as before.
TEST(TestTemporariesRefused, WhatTheCallerHoldsIsStillTaken) {
  EXPECT_TRUE((std::is_constructible_v<render::Svg, const Theme&, const render::Notation&>));
  EXPECT_TRUE((std::is_constructible_v<render::Text, const Theme&, const render::Notation&>));
  EXPECT_TRUE((std::is_constructible_v<render::Layout, const render::Metrics&, const render::Notation&>));
  EXPECT_TRUE((std::is_constructible_v<render::SequenceComposer, const render::Metrics&, const render::Notation&>));
  EXPECT_TRUE((std::is_constructible_v<render::SequenceProjection, const render::IrDocument&, const render::Notation&>));
  EXPECT_TRUE(FactoryTakes<const render::Notation&>::value);

  const Theme theme;
  const render::Notation notation;
  const auto doc = render::IrDocument::parse(R"J({"ir": 1, "title": "g", "nodes": [{"id": "x", "kind": "node", "label": "x"}], "edges": []})J");
  EXPECT_NE(render::Svg(theme, notation).render(doc).find("data-id=\"x\""), std::string::npos);
}

/// A tree reader keeps a reference to the parsed file, so a temporary file is refused where it is written (DCD-12,
/// DS-864): `TreeReader(parser.parseText(...))` compiled and read the file after it ended. A held file is still read.
// @verifies VER-00891-1
TEST(TestTemporariesRefused, ATreeReaderRefusesATemporaryFileAndReadsAHeldOne) {
  EXPECT_FALSE((std::is_constructible_v<drift::core::parse::TreeReader, drift::core::parse::ParsedFile>));
  EXPECT_TRUE((std::is_constructible_v<drift::core::parse::TreeReader, const drift::core::parse::ParsedFile&>));
}
