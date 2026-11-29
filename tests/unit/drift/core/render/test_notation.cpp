#include <gtest/gtest.h>

#include "sketch/Notation.hpp"
#include "drift/core/render/Notation.hpp"

namespace {

using Shape = drift::core::render::Notation::Shape;
using Tip = drift::core::render::Notation::Tip;

/// The badge a node carries is the language's letter, the same in the SVG and in the text drawing (DS-118).
TEST(TestNotation, EachClassifierHasTheBadgeLetterTheLanguageGivesIt) {
  const drift::core::render::Notation& n = sketch::notation();
  EXPECT_EQ(n.badgeOf("dial", false), "d");
  EXPECT_EQ(n.badgeOf("gauge", true), "G");
  EXPECT_EQ(n.badgeOf("widget", false), "W");
  EXPECT_EQ(n.badgeOf("", true), "X");  // an abstract box names no classifier
  EXPECT_EQ(n.badgeOf("", false), "B");
  EXPECT_EQ(n.badgeOf("lever", false), "L");  // one the table does not name: its first letter
}

TEST(TestNotation, ASectionHoldsMembersWhenTheLanguageSaysItDoes) {
  const drift::core::render::Notation& n = sketch::notation();
  EXPECT_TRUE(n.holdsMembers("fields"));
  EXPECT_TRUE(n.holdsMembers("actions"));
  for (const char* offered : {"attributes", "methods", "group", "widget", "gauge", "dial"})
    EXPECT_FALSE(n.holdsMembers(offered)) << offered;  // a compartment of a closed box: names, all of that kind
}

/// The core names no language (driftcore L4 to L7): what the notation does not hold is drawn plainly.
TEST(TestNotation, AWordTheNotationDoesNotHoldIsDrawnPlainly) {
  const drift::core::render::Notation none;
  EXPECT_EQ(none.badgeOf("", false), "");
  EXPECT_EQ(none.badgeOf("class", false), "C");  // its initial
  EXPECT_EQ(none.shapeOf("box"), Shape::plain);
  EXPECT_EQ(none.edgeOf("inheritance").svg, Tip::none);
  EXPECT_EQ(none.edgeOf("inheritance").text, Tip::arrow);
  EXPECT_FALSE(none.edgeOf("inheritance").hierarchy);
  EXPECT_FALSE(none.isActor("actor"));
  EXPECT_FALSE(none.isLane("lifeline"));
  EXPECT_FALSE(none.routesCurved("state"));
}

/// What a language says of its words is what the drawing reads: its shapes, edges, actor and curves.
TEST(TestNotation, EachWordIsDrawnAsTheLanguageSays) {
  const drift::core::render::Notation& n = sketch::notation();
  EXPECT_EQ(n.shapeOf("initial"), Shape::start);
  EXPECT_EQ(n.shapeOf("state"), Shape::capsule);
  EXPECT_TRUE(n.isLane("lifeline"));
  EXPECT_TRUE(n.isActor("actor"));
  EXPECT_TRUE(n.edgeOf("realization").hierarchy);
  EXPECT_TRUE(n.edgeOf("realization").dashed);
  EXPECT_TRUE(n.edgeOf("composition").atSource);
  EXPECT_EQ(n.edgeOf("aggregation").svg, Tip::diamond);
  EXPECT_EQ(n.edgeOf("attachment").text, Tip::none);
  EXPECT_TRUE(n.routesCurved("flow"));  // a flow diagram's edges are curves (DS-443)
  EXPECT_FALSE(n.routesCurved("state"));
}

}  // namespace

namespace {

/// A node kind carries its badge as a capsule, or a dashed frame, only when the language says so (DS-524).
TEST(TestNotation, ANodeKindIsBadgedOrDashedOnlyWhenTheLanguageSaysSo) {
  drift::core::render::Notation n;
  EXPECT_FALSE(n.isBadged("node"));
  EXPECT_FALSE(n.isDashed("latent"));
  n.badged("node").badged("latent").dashed("latent");
  EXPECT_TRUE(n.isBadged("node"));
  EXPECT_TRUE(n.isBadged("latent"));
  EXPECT_TRUE(n.isDashed("latent"));
  EXPECT_FALSE(n.isDashed("node"));
  EXPECT_FALSE(sketch::notation().isBadged("state"));  // sketch's capsule keeps no badge
  drift::core::render::EdgeStyle bidirected;
  EXPECT_FALSE(bidirected.bothEnds);
  n.edge("bidirected", {Tip::arrow, Tip::arrow, true, false, false, true});
  EXPECT_TRUE(n.edgeOf("bidirected").bothEnds);
}

/// The least width of a node with no stereotype is 16 units unless the language says otherwise (DS-546).
TEST(TestNotation, TheLeastWidthOfANodeWithNoStereotypeIsTheLanguages) {
  drift::core::render::Notation n;
  EXPECT_EQ(n.leastWidthOf(), 16);
  EXPECT_EQ(sketch::notation().leastWidthOf(), 16);  // sketch keeps it
  n.leastWidth(0);
  EXPECT_EQ(n.leastWidthOf(), 0);
}

/// A classifier's CSS class is the language's prefix and its name (DS-562): "pr-classifier-" unless the language says
/// another.
TEST(TestNotation, AClassifiersClassIsTheLanguagesPrefixAndItsName) {
  drift::core::render::Notation n;
  EXPECT_EQ(n.classifierClassOf("widget"), "pr-classifier-widget");
  n.classifierPrefix("sk-");
  EXPECT_EQ(n.classifierClassOf("widget"), "sk-widget");
  EXPECT_EQ(sketch::notation().classifierClassOf("gauge"), "pr-classifier-gauge");
}

}  // namespace
