#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "viewer/ShopScene.hpp"
#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/format/Format.hpp"
#include "drift/core/scene/Placer.hpp"
#include "drift/core/viewer/Assets.hpp"
#include "drift/core/viewer/PagePlacer.hpp"
#include "drift/core/viewer/SceneDescription.hpp"
#include "drift/core/viewer/ViewerPage.hpp"

namespace {

using drift::core::emit::SinkFactory;
using drift::core::format::FormatOptions;
using drift::core::format::common::Packing;
using drift::core::scene::Measures;
using drift::core::scene::PlacedScene;
using drift::core::scene::Placer;
using drift::core::scene::SceneDocument;
using drift::core::scene::SizeRule;
using drift::core::testing::HashIdentities;
using drift::core::viewer::Assets;
using drift::core::viewer::PagePlacer;
using drift::core::viewer::SceneDescription;
using drift::core::viewer::ViewerPage;

/// A measured scene, as a tool hands it (DS-1334, DS-1348): a package of two modules, units with public and private
/// rows, an interface realised by a unit and a unit inheriting from another.
SceneDocument placedShop() {
  SceneDocument doc;
  const auto add = [&](const std::string& id, const std::string& kind, const std::string& parent, Measures m,
                       const std::string& vis = "+") {
    drift::core::scene::Node n;
    n.id = id;
    n.kind = kind;
    n.parent = parent;
    n.label = id.substr(id.rfind(':') == std::string::npos ? 0 : id.rfind(':') + 1);
    n.stereotype = kind == "row" ? "attribute" : kind == "unit" ? "class" : "";
    n.visibility = vis;
    n.measures = m;
    doc.nodes.push_back(n);
  };
  add("shop", "package", "", {60});
  add("shop.cart", "module", "shop", {80});
  add("shop.cart::Cart", "unit", "shop.cart", {120});
  add("shop.cart::Cart#lines", "row", "shop.cart::Cart", {0, 160, 40});
  add("shop.cart::Cart#total", "row", "shop.cart::Cart", {0, 140, 40});
  add("shop.cart::Cart#cache", "row", "shop.cart::Cart", {0, 390, 50}, "-");
  add("shop.cart::Cart#dirty", "row", "shop.cart::Cart", {0, 120, 40}, "-");
  add("shop.cart::Line", "unit", "shop.cart", {100});
  add("shop.cart::Line#qty", "row", "shop.cart::Line", {0, 110, 30});
  add("shop.cart::Money", "unit", "shop.cart", {110});
  add("shop.cart::Money#cents", "row", "shop.cart::Money", {0, 130, 40});
  add("shop.cart::Money#round", "row", "shop.cart::Money", {0, 200, 40}, "-");
  add("shop.pay", "module", "shop", {70});
  add("shop.pay::IPayment", "interface", "shop.pay", {130});
  add("shop.pay::IPayment#pay", "row", "shop.pay::IPayment", {0, 180, 30});
  add("shop.pay::Card", "unit", "shop.pay", {100});
  add("shop.pay::Card#number", "row", "shop.pay::Card", {0, 150, 50});
  add("shop.pay::Card#pin", "row", "shop.pay::Card", {0, 100, 30}, "-");
  add("shop.pay::Gift", "unit", "shop.pay", {100});
  add("shop.pay::Gift#code", "row", "shop.pay::Gift", {0, 120, 40});
  add("shop.pay::Voucher", "unit", "shop.pay", {110});
  add("shop.pay::Voucher#expires", "row", "shop.pay::Voucher", {0, 170, 50});
  doc.links.push_back({"shop.pay::Card", "shop.pay::IPayment", "realises", 1, "", {}});
  doc.links.push_back({"shop.pay::Voucher", "shop.pay::Gift", "inherits", 1, "", {}});
  doc.links.push_back({"shop.cart::Cart", "shop.pay::IPayment", "uses", 1, "", {}});
  doc.placement.package = {40, 60, 40, 40, 40, 1.6, 0, 0, 0, 0};
  doc.placement.module = {24, 46, 24, 24, 22, 1.5, 260};
  doc.placement.root = {0, 0, 0, 0, 80, 1.6, 0};
  doc.placement.inherits = {"inherits", "realises"};
  return doc;
}

std::string described(const SceneDocument& doc) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  SceneDescription(doc, identities).describe(*sink);
  return sink->result();
}

std::string fileText(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream s;
  s << in.rdbuf();
  return s.str();
}

/// What PagePlacer answers, as the placement it stands for: the world, then each node's shown flag and box.
std::vector<double> flat(const PlacedScene& p) {
  std::vector<double> out{p.world.x, p.world.y, p.world.w, p.world.h};
  for (std::size_t i = 0; i < p.boxes.size(); ++i)
    out.insert(out.end(), {p.shown[i] ? 1.0 : 0.0, p.boxes[i].x, p.boxes[i].y, p.boxes[i].w, p.boxes[i].h});
  return out;
}

/// The asks the viewer's tests replay through placer.wasm, with what the native placer answers to each.
const std::vector<std::string>& asks() {
  static const std::vector<std::string> list = {
      "{}",
      R"({"rules":[["*","hide-private","yes"]]})",
      R"({"isolated":["shop.cart::Money","shop.pay::Card"]})",
      R"({"rules":[["id shop.cart","layout","collapsed"]]})",
      R"({"rules":[["id shop.pay","layout","list"],["id shop.cart::Cart","layout","table"]]})",
      R"({"rules":[["*","hide-private","yes"]],"isolated":["shop.pay"],"follow":false})",
  };
  return list;
}

/// The page's placer reads the scene as the core writes it and places it as the core does: its first answer is the
/// page's own placement, every member drawn (REQ-01733-3, DS-1349).
TEST(TestPagePlacer, ItReadsTheSceneAsTheCoreWritesItAndPlacesItAsTheCoreDoes) {
  const SceneDocument doc = placedShop();
  PagePlacer page(described(doc));
  ASSERT_TRUE(page.ready()) << page.error();
  EXPECT_EQ(page.nodes(), static_cast<int>(doc.nodes.size()));
  EXPECT_EQ(page.result(), flat(Placer(doc, doc.placement).place({})));
}

/// Its rules and isolation are the core's, and it follows the page's placement unless the ask says not to
/// (REQ-01733-3, DS-1349).
TEST(TestPagePlacer, ItsRulesAndIsolationAreTheCoresFollowingThePagesPlacement) {
  const SceneDocument doc = placedShop();
  const Placer placer(doc, doc.placement);
  const auto widths = placer.place({}).widths;
  PagePlacer page(described(doc));
  ASSERT_TRUE(page.place(R"({"rules":[["*","hide-private","yes"],["id shop.cart","layout","list"]]})"));
  EXPECT_EQ(page.result(), flat(placer.place({{"*", "hide-private", "yes"}, {"id shop.cart", "layout", "list"}}, &widths)));
  const std::set<std::string> isolated{"shop.pay::Card", "shop.cart::Line"};
  ASSERT_TRUE(page.place(R"({"isolated":["shop.pay::Card","shop.cart::Line"]})"));
  EXPECT_EQ(page.result(), flat(placer.place({}, &widths, &isolated)));
  ASSERT_TRUE(page.place(R"({"isolated":["shop.pay::Card","shop.cart::Line"],"follow":false})"));
  EXPECT_EQ(page.result(), flat(placer.place({}, nullptr, &isolated)));
}

/// A scene it cannot place leaves it not ready, saying why, and throws nothing: broken JSON, no object, no nodes, no
/// placement, as a scene written before every scene carried one (REQ-01733-3, DS-1349, DS-1348).
TEST(TestPagePlacer, ASceneItCannotPlaceLeavesItNotReadySayingWhy) {
  nlohmann::json unplaced = nlohmann::json::parse(described(placedShop()));
  unplaced.erase("placement");
  for (const std::string& scene : {std::string("{\"nodes\": ["), std::string("[1, 2]"), std::string("{\"fields\": {}}"),
                                   unplaced.dump(), std::string()}) {
    PagePlacer page(scene);
    EXPECT_FALSE(page.ready()) << scene.substr(0, 40);
    EXPECT_FALSE(page.error().empty()) << scene.substr(0, 40);
    EXPECT_FALSE(page.place("{}"));
  }
}

/// A node or link of the wrong types is read as what it lacks, not thrown on: an identity that is a number, measures
/// that are text, a parent past the end (REQ-01733-3, DS-1349).
TEST(TestPagePlacer, ARecordOfTheWrongTypesIsReadAsWhatItLacks) {
  const std::string scene = R"({"fields":{"node":["id","kind","parent","visibility","measures"],"link":["from","to","kind"]},
    "nodes":[["m","module",-1,"+",[80,0,0,-1]],[7,"unit",0,"+","wide"],["m::B","unit",99,"+",[100,0,0,-1]],"odd"],
    "links":[[0,1,5],["a","b","inherits"],[9,9,"inherits"]],"placement":{"unit":{"minW":"wide"},"trees":"yes"}})";
  PagePlacer page(scene);
  ASSERT_TRUE(page.ready()) << page.error();
  EXPECT_EQ(page.nodes(), 4);
  EXPECT_EQ(page.result().size(), 4u + 5u * 4u);
}

/// A broken ask is refused, saying why, and the last placement is kept (REQ-01733-3, DS-1349).
TEST(TestPagePlacer, ABrokenAskIsRefusedAndTheLastPlacementKept) {
  PagePlacer page(described(placedShop()));
  ASSERT_TRUE(page.place(R"({"rules":[["*","hide-private","yes"]]})"));
  const std::vector<double> kept = page.result();
  for (const char* ask : {"{\"rules\": [", "[]", R"({"rules":"all"})", R"({"rules":[["*","layout"]]})",
                          R"({"rules":[["*","layout",3]]})", R"({"isolated":"shop"})"}) {
    EXPECT_FALSE(page.place(ask)) << ask;
    EXPECT_FALSE(page.error().empty()) << ask;
    EXPECT_EQ(page.result(), kept) << ask;
  }
  EXPECT_TRUE(page.place("{}"));
  EXPECT_TRUE(page.error().empty());
}

/// The page carries the core's placer, placer.wasm's bytes packed beside the scene; a page of several workspaces set
/// apart, which the viewer places nowhere again, goes without it (REQ-01733-3, DS-1349, DS-1348).
TEST(TestPagePlacer, APageCarriesThePlacerUnlessItsWorkspacesAreSetApart) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  const std::string page = ViewerPage(identities).write(placedShop(), FormatOptions{"shop"}, *sink);
  const std::string mark = "const PLACER='";
  const size_t at = page.find(mark);
  ASSERT_NE(at, std::string::npos);
  const std::string pack = page.substr(at + mark.size(), page.find('\'', at + mark.size()) - at - mark.size());
  EXPECT_EQ(pack, Assets::placerPack());  // as it is compiled in: the page packs nothing for it (DS-1351)
  EXPECT_EQ(page.find(pack), page.rfind(pack));  // once, a resource of its own beside the viewer's code and the scene
  const std::string bytes = Packing::unpack(pack);
  EXPECT_EQ(bytes, Assets::placer());
  EXPECT_EQ(bytes.substr(0, 4), std::string("\0asm", 4));
  auto shopSink = SinkFactory::json(false);
  EXPECT_NE(ViewerPage(identities).write(drift::core::testing::ShopScene::make(), FormatOptions{"shop"}, *shopSink).find(mark), std::string::npos);
  SceneDocument two = placedShop();
  two.specs = {"shop.cart", "shop.pay"};
  auto twoSink = SinkFactory::json(false);
  EXPECT_EQ(ViewerPage(identities).write(two, FormatOptions{"two"}, *twoSink).find(mark), std::string::npos);
}

/// The placer compiled in is viewer/placer.wasm, byte for byte (REQ-01733-3, DS-1349).
TEST(TestPagePlacer, ThePlacerCompiledInIsViewersPlacerWasm) {
  EXPECT_EQ(Assets::placer(), fileText(std::string(DRIFTCORE_VIEWER_DIR) + "/placer.wasm"));
}

/// The pack compiled in is viewer/placer.pack, and it unpacks to viewer/placer.wasm, byte for byte: whoever builds
/// placer.wasm again writes its pack with it (tools/placer_wasm.sh), or this fails (REQ-01733-3, DS-1351).
TEST(TestPagePlacer, ThePackCompiledInIsViewersPlacerPackAndUnpacksToPlacerWasm) {
  std::string kept = fileText(std::string(DRIFTCORE_VIEWER_DIR) + "/placer.pack");
  while (!kept.empty() && (kept.back() == '\n' || kept.back() == '\r')) kept.pop_back();  // one line, ended as text is
  EXPECT_EQ(Assets::placerPack(), kept);
  EXPECT_EQ(Packing::unpack(Assets::placerPack()), fileText(std::string(DRIFTCORE_VIEWER_DIR) + "/placer.wasm"));
}

/// The scene the viewer's tests place through placer.wasm (tests/integration/viewer/placer.test.ts) is the measured
/// shop as the core describes it, and beside it what the native placer answers to each of their asks, so the browser's
/// build is held to the native one, number for number. DRIFTCORE_WRITE_FIXTURES=1 writes both anew (REQ-01733-3).
TEST(TestPagePlacer, TheViewerTestsPlacedSceneAndAnswersAreWhatTheCoreWrites) {
  const std::string scene = described(placedShop());
  PagePlacer page(scene);
  nlohmann::json answers = nlohmann::json::array();
  for (const std::string& ask : asks()) {
    ASSERT_TRUE(page.place(ask)) << page.error();
    answers.push_back({{"ask", nlohmann::json::parse(ask)}, {"result", page.result()}});
  }
  const std::string dir = std::string(DRIFTCORE_SOURCE_DIR) + "/tests/fixtures/viewer/";
  const char* write = std::getenv("DRIFTCORE_WRITE_FIXTURES");
  if (write != nullptr && std::string(write) == "1") {
    std::ofstream(dir + "placed.scene.json", std::ios::binary) << scene << "\n";
    std::ofstream(dir + "placed.answers.json", std::ios::binary) << answers.dump(1) << "\n";
  }
  EXPECT_EQ(fileText(dir + "placed.scene.json"), scene + "\n");
  EXPECT_EQ(nlohmann::json::parse(fileText(dir + "placed.answers.json")), answers);
}

/// The measured shop with a tool's layer and a design's style block (DS-1336): the cart laid out as a table, the
/// payments dimmed, realisations drawn at rest, and a rule that matches nothing.
SceneDocument styledShop() {
  SceneDocument doc = placedShop();
  doc.styles = {{drift::core::scene::StyleLayer::Tool, "", 1, "kind class: accent hue-1, letter C"},
                {drift::core::scene::StyleLayer::Design, "design/style.ds", 1,
                 "in shop.pay: dim\nid shop.cart::Cart: layout table\nlink realises: draw arrow, color #4f8f7a\nid shop.gone: bold"}};
  return doc;
}

/// The asks the viewer's tests replay over the styled shop: the reader's and the agent's layers.
const std::vector<std::string>& styledAsks() {
  static const std::vector<std::string> list = {
      "{}",
      R"({"layers":{"reader":"node row visibility -: hidden"}})",
      R"({"layers":{"reader":"id shop.cart::Cart: layout rows"}})",
      R"({"layers":{"agent":"id shop.pay::Card: fill #3a3320","reader":"id shop.cart: layout collapsed"}})",
  };
  return list;
}

/// A scene with style sources is placed by the looks its rules resolve to, as the core placed the page; the reader's
/// and the agent's layers are read after the scene's own, and the looks come back shaped as the scene's (REQ-01744-1).
TEST(TestPagePlacer, ItResolvesTheLayersAfterTheScenesOwnAndPlacesByTheLooks) {
  const SceneDocument doc = styledShop();
  const std::string scene = described(doc);
  PagePlacer page(scene);
  ASSERT_TRUE(page.ready()) << page.error();
  const nlohmann::json written = nlohmann::json::parse(scene);
  // its first answer is the page's own placement: the boxes the core wrote, the table's rows lower
  for (int i = 0; i < page.nodes(); ++i) {
    const auto& box = written["nodes"][i][7];
    ASSERT_FALSE(box.is_null());
    EXPECT_EQ(page.result()[4 + 5 * i + 1], box[0].get<double>()) << doc.nodes[i].id;
  }
  const nlohmann::json looks = nlohmann::json::parse(page.looks());
  EXPECT_EQ(looks["sets"], written["looks"]["sets"]);
  EXPECT_EQ(looks["unmatched"], nlohmann::json::array({4}));  // id shop.gone
  // the reader's rows win over the design's table: Cart's first row one header row higher
  const int cart = 2, lines = 3;
  const double table = page.result()[4 + 5 * lines + 2] - page.result()[4 + 5 * cart + 2];
  ASSERT_TRUE(page.place(styledAsks()[2])) << page.error();
  EXPECT_LT(page.result()[4 + 5 * lines + 2] - page.result()[4 + 5 * cart + 2], table);
  // the reader hides private rows; the agent's rule is in the looks, after the scene's own rules
  ASSERT_TRUE(page.place(styledAsks()[1])) << page.error();
  EXPECT_EQ(page.result()[4 + 5 * 5], 0.0);  // Cart#cache, private
  ASSERT_TRUE(page.place(styledAsks()[3])) << page.error();
  const nlohmann::json after = nlohmann::json::parse(page.looks());
  EXPECT_EQ(after["rules"].back(), nlohmann::json::parse(R"(["reader","",1,"id shop.cart"])"));
  EXPECT_EQ(after["rules"][after["rules"].size() - 2], nlohmann::json::parse(R"(["agent","",1,"id shop.pay::Card"])"));
  EXPECT_EQ(page.result()[4 + 5 * cart], 0.0);  // inside the folded module
  EXPECT_FALSE(page.place(R"({"layers":{"reader":3}})"));
  EXPECT_EQ(page.error(), "the reader's layer is not text");
}

/// The styled shop as the core describes it, and what the native placer answers to each of its asks with the looks
/// it resolves, for the viewer's tests of the looks. DRIFTCORE_WRITE_FIXTURES=1 writes both anew (REQ-01744-1).
TEST(TestPagePlacer, TheViewerTestsStyledSceneAndAnswersAreWhatTheCoreWrites) {
  const std::string scene = described(styledShop());
  PagePlacer page(scene);
  nlohmann::json answers = nlohmann::json::array();
  for (const std::string& ask : styledAsks()) {
    ASSERT_TRUE(page.place(ask)) << page.error();
    answers.push_back({{"ask", nlohmann::json::parse(ask)}, {"result", page.result()}, {"looks", nlohmann::json::parse(page.looks())}});
  }
  const std::string dir = std::string(DRIFTCORE_SOURCE_DIR) + "/tests/fixtures/viewer/";
  const char* write = std::getenv("DRIFTCORE_WRITE_FIXTURES");
  if (write != nullptr && std::string(write) == "1") {
    std::ofstream(dir + "styled.scene.json", std::ios::binary) << scene << "\n";
    std::ofstream(dir + "styled.answers.json", std::ios::binary) << answers.dump(1) << "\n";
  }
  EXPECT_EQ(fileText(dir + "styled.scene.json"), scene + "\n");
  EXPECT_EQ(nlohmann::json::parse(fileText(dir + "styled.answers.json")), answers);
}

}  // namespace
