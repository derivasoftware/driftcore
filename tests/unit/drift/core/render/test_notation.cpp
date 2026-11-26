#include <gtest/gtest.h>

#include "driftspec/Notation.hpp"
#include "drift/core/render/Notation.hpp"

namespace {

using Shape = drift::core::render::Notation::Shape;
using Tip = drift::core::render::Notation::Tip;

/// The badge a node carries is the language's letter, the same in the SVG and in the text drawing (DS-118).
TEST(TestNotation, EachClassifierHasTheBadgeLetterTheLanguageGivesIt) {
  const drift::core::render::Notation& n = driftspec::notation();
  EXPECT_EQ(n.badgeOf("function", false), "f");
  EXPECT_EQ(n.badgeOf("interface", true), "I");
  EXPECT_EQ(n.badgeOf("constraint", false), "K");
  EXPECT_EQ(n.badgeOf("", true), "A");  // an abstract class names no classifier
  EXPECT_EQ(n.badgeOf("", false), "C");
  EXPECT_EQ(n.badgeOf("usecase", false), "U");  // one the table does not name: its first letter
}

TEST(TestNotation, ASectionHoldsMembersWhenTheLanguageSaysItDoes) {
  const drift::core::render::Notation& n = driftspec::notation();
  EXPECT_TRUE(n.holdsMembers("attributes"));
  EXPECT_TRUE(n.holdsMembers("methods"));
  for (const char* offered : {"package", "namespace", "interface", "class", "dataclass", "enum", "function"})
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

/// What a language says of its words is what the drawing reads: DriftSpec's shapes, edges, actor and curves.
TEST(TestNotation, EachWordIsDrawnAsTheLanguageSays) {
  const drift::core::render::Notation& n = driftspec::notation();
  EXPECT_EQ(n.shapeOf("initial"), Shape::start);
  EXPECT_EQ(n.shapeOf("state"), Shape::capsule);
  EXPECT_TRUE(n.isLane("lifeline"));
  EXPECT_TRUE(n.isActor("actor"));
  EXPECT_TRUE(n.edgeOf("realization").hierarchy);
  EXPECT_TRUE(n.edgeOf("realization").dashed);
  EXPECT_TRUE(n.edgeOf("composition").atSource);
  EXPECT_EQ(n.edgeOf("aggregation").svg, Tip::diamond);
  EXPECT_EQ(n.edgeOf("attachment").text, Tip::none);
  EXPECT_TRUE(n.routesCurved("state"));  // a state diagram's edges are curves (DS-443)
  EXPECT_FALSE(n.routesCurved("class"));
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
  EXPECT_FALSE(driftspec::notation().isBadged("state"));  // DriftSpec's capsule keeps no badge
  drift::core::render::EdgeStyle bidirected;
  EXPECT_FALSE(bidirected.bothEnds);
  n.edge("bidirected", {Tip::arrow, Tip::arrow, true, false, false, true});
  EXPECT_TRUE(n.edgeOf("bidirected").bothEnds);
}

/// The least width of a node with no stereotype is 16 units unless the language says otherwise (DS-546).
TEST(TestNotation, TheLeastWidthOfANodeWithNoStereotypeIsTheLanguages) {
  drift::core::render::Notation n;
  EXPECT_EQ(n.leastWidthOf(), 16);
  EXPECT_EQ(driftspec::notation().leastWidthOf(), 16);  // DriftSpec keeps it
  n.leastWidth(0);
  EXPECT_EQ(n.leastWidthOf(), 0);
}

}  // namespace
