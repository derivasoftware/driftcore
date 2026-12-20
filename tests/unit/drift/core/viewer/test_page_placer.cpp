#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/viewer/PagePlacer.hpp"

namespace {

using drift::core::viewer::PagePlacer;

/// A module of two units, written as SceneDescription writes a placed scene: the columns by name, the parent by
/// index, each node's measures last, and the profile (DS-1349).
const char* const kScene = R"({"fields":{"node":["id","kind","parent","visibility","measures"],"link":["from","to","kind"]},
  "nodes":[["m","module",-1,"+",[80,0,0,-1]],["m::A","unit",0,"+",[100,0,0,-1]],["m::A#x","row",1,"+",[0,200,40,-1]],
           ["m::A#y","row",1,"-",[0,120,40,-1]],["m::B","unit",0,"+",[300,0,0,-1]]],
  "links":[[4,1,"inherits"]],
  "placement":{"module":{"left":24,"top":46,"right":24,"bottom":24,"gap":22,"factor":1.5,"atLeast":260},"trees":false}})";

/// The page's placer reads the scene and answers the world and, for each node, whether it is shown and its box, as
/// numbers; its first answer every node shown (DS-1349).
TEST(TestPagePlacer, ItAnswersTheWorldThenEachNodesShownFlagAndBox) {
  PagePlacer page(kScene);
  ASSERT_TRUE(page.ready()) << page.error();
  EXPECT_TRUE(page.error().empty());
  EXPECT_EQ(page.nodes(), 5);
  const std::vector<double>& r = page.result();
  ASSERT_EQ(r.size(), 4u + 5u * 5u);
  for (int i = 0; i < 5; ++i) EXPECT_EQ(r[4 + 5 * i], 1.0) << i;
  EXPECT_DOUBLE_EQ(r[4 + 5 * 1 + 3], 200);  // m::A as wide as its widest row
  EXPECT_DOUBLE_EQ(r[4 + 5 * 4 + 3], 300);  // m::B as wide as its head
  EXPECT_GT(r[2], 0);
}

/// An ask's rules hide what they say, its isolation shows only what it names, and a broken one is refused (DS-1349).
TEST(TestPagePlacer, AnAsksRulesAndIsolationAreApplied) {
  PagePlacer page(kScene);
  ASSERT_TRUE(page.place(R"({"rules":[["*","hide-private","yes"]]})"));
  EXPECT_EQ(page.result()[4 + 5 * 3], 0.0);  // m::A#y, private
  ASSERT_TRUE(page.place(R"({"isolated":["m::B"]})"));
  EXPECT_EQ(page.result()[4 + 5 * 0], 0.0);  // the module around it
  EXPECT_EQ(page.result()[4 + 5 * 4], 1.0);
  EXPECT_FALSE(page.place("not json"));
  EXPECT_EQ(page.error(), "the ask is not a JSON object");
}

/// A scene with no placement is not placed, and says so (DS-1349).
TEST(TestPagePlacer, ASceneWithNoPlacementIsNotReady) {
  PagePlacer page(R"({"fields":{"node":["id"]},"nodes":[["m"]]})");
  EXPECT_FALSE(page.ready());
  EXPECT_EQ(page.error(), "the scene carries no placement");
  EXPECT_EQ(page.nodes(), 0);
  EXPECT_TRUE(page.result().empty());
}

/// The same module with a design's style block: m::A collapsed by its rules (DS-1336).
const char* const kStyled = R"({"fields":{"node":["id","kind","parent","visibility","measures"],"link":["from","to","kind"]},
  "nodes":[["m","module",-1,"+",[80,0,0,-1]],["m::A","unit",0,"+",[100,0,0,-1]],["m::A#x","row",1,"+",[0,200,40,-1]],
           ["m::A#y","row",1,"-",[0,120,40,-1]],["m::B","unit",0,"+",[300,0,0,-1]]],
  "links":[[4,1,"inherits"]],
  "looks":{"sources":[["design","s.ds",1,"id m::A: layout collapsed\nid m::gone: bold"]]},
  "placement":{"module":{"left":24,"top":46,"right":24,"bottom":24,"gap":22,"factor":1.5,"atLeast":260},"trees":false}})";

/// A scene with style sources is placed by the looks they resolve to; the agent's and the reader's layers are read
/// after the scene's own, the reader's winning, and the looks come back with every rule and what matches nothing.
TEST(TestPagePlacer, ItResolvesTheLayersAfterTheScenesOwnAndPlacesByTheLooks) {
  PagePlacer page(kStyled);
  ASSERT_TRUE(page.ready()) << page.error();
  EXPECT_EQ(page.result()[4 + 5 * 2], 0.0);  // m::A#x, inside the collapsed unit
  const std::string looks = page.looks();
  EXPECT_NE(looks.find(R"(["design","s.ds",1,"id m::A"])"), std::string::npos) << looks;
  EXPECT_NE(looks.find(R"("unmatched":[1])"), std::string::npos) << looks;
  ASSERT_TRUE(page.place(R"({"layers":{"reader":"id m::A: layout rows","agent":"id m::B: bold"}})")) << page.error();
  EXPECT_EQ(page.result()[4 + 5 * 2], 1.0);  // the reader's rows win
  const std::string after = page.looks();
  EXPECT_LT(after.find(R"(["agent","",1,"id m::B"])"), after.find(R"(["reader","",1,"id m::A"])")) << after;
  ASSERT_TRUE(page.place(R"({"layers":{"reader":"node row visibility -: hidden"}})")) << page.error();
  EXPECT_EQ(page.result()[4 + 5 * 3], 0.0);  // m::A#y, private: hidden even though the unit is collapsed already
  EXPECT_FALSE(page.place(R"({"layers":{"reader":3}})"));
  EXPECT_EQ(page.error(), "the reader's layer is not text");
}

}  // namespace
