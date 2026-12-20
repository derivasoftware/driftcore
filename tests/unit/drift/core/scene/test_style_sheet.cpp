#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/scene/StyleSheet.hpp"

namespace {

using drift::core::scene::StyleLayer;
using drift::core::scene::StyleSheet;

/// What one rule written alone leaves as a problem; "" when it is read.
std::string problemOf(const std::string& rule) {
  const StyleSheet sheet({{StyleLayer::Design, "s.ds", 1, rule}});
  return sheet.problems().empty() ? "" : sheet.problems().front().message;
}

/// A layer's word names it, and a word that names none says so; a key the language lacks weighs nothing (DS-1336).
TEST(TestStyleSheet, ALayerIsNamedByItsWord) {
  StyleLayer l = StyleLayer::Core;
  for (StyleLayer each : {StyleLayer::Core, StyleLayer::Tool, StyleLayer::Design, StyleLayer::Agent, StyleLayer::Reader}) {
    ASSERT_TRUE(StyleSheet::named(StyleSheet::word(each), l));
    EXPECT_EQ(l, each);
  }
  EXPECT_FALSE(StyleSheet::named("owner", l));
  EXPECT_EQ(StyleSheet::weight("colour"), 0);
}

/// Each property takes what its list says: a colour, a flag, one word, a dash, a number or one of its words; a node's
/// properties are not a relation's.
TEST(TestStyleSheet, APropertyTakesOnlyWhatItsListSays) {
  EXPECT_EQ(problemOf("kind class: accent #4f8f7a, fill hue-3, bold yes, letter C, dash 4 2, layout table"), "");
  EXPECT_NE(problemOf("kind class: bold maybe"), "");
  EXPECT_NE(problemOf("kind class: layout spiral"), "");
  EXPECT_NE(problemOf("kind class: dash 4 x"), "");
  EXPECT_NE(problemOf("kind class: letter two words"), "");
  EXPECT_NE(problemOf("kind class: draw arrow"), "");  // a relation's
  EXPECT_EQ(problemOf("link uses: draw touch, width 1.5, head diamond, tail none, dash none, color hue-2"), "");
  EXPECT_NE(problemOf("link uses: width 1.5.2"), "");
  EXPECT_NE(problemOf("link uses: head star"), "");
  EXPECT_NE(problemOf("link uses: bold yes"), "");  // a node's
}

/// A selector is written with a node's keys, or after link with a relation's.
TEST(TestStyleSheet, ASelectorTakesOnlyItsKeys) {
  EXPECT_EQ(problemOf("role type kind class tag abstract visibility - in p id p::A node unit: dim"), "");
  EXPECT_NE(problemOf("colour red: dim"), "");
  EXPECT_EQ(problemOf("link kind uses role use from p to q: dash none"), "");
  EXPECT_NE(problemOf("link in p: dash none"), "");
}

}  // namespace
