// @verifies VER-01738-1
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/format/Format.hpp"
#include "drift/core/scene/Placer.hpp"
#include "drift/core/scene/StyleSheet.hpp"
#include "drift/core/viewer/Assets.hpp"
#include "drift/core/viewer/SceneDescription.hpp"
#include "drift/core/viewer/ViewerPage.hpp"
#include "viewer/ShopScene.hpp"

namespace {

using drift::core::emit::SinkFactory;
using drift::core::format::FormatOptions;
using drift::core::format::common::Packing;
using drift::core::testing::HashIdentities;
using drift::core::testing::ShopScene;
using drift::core::viewer::Assets;
using drift::core::viewer::SceneDescription;
using drift::core::viewer::ViewerPage;

/// The text between a mark and the next quote: a pack the page carries.
std::string packAfter(const std::string& page, const std::string& mark) {
  const auto from = page.find(mark);
  if (from == std::string::npos) return "";
  const auto start = from + mark.size();
  return page.substr(start, page.find('\'', start) - start);
}

std::string fileText(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  std::stringstream text;
  text << in.rdbuf();
  return text.str();
}

/// A shop's history as a timeline's box lives write it: the package from the first step, Cart from the second.
std::string shopLives() {
  return R"({"boxes":[{"key":"shop","kind":"package","life":[[0,2]],"parent":-1,"weight":1},)"
         R"({"key":"shop::Cart","kind":"class","life":[[1,2]],"parent":0,"weight":3}],)"
         R"("steps":["r0","r1"],"touched":[[[0,"added"]],[[1,"added"]]]})";
}

/// Several workspaces read together (DS-947) are named in the scene by their roots, so the viewer tells a workspace
/// from a top-level box (DS-952): two or more are written as their nodes, as read; one workspace writes none, and a
/// workspace two top-level boxes make is still one.
// @verifies VER-01724-1
TEST(TestViewerPage, TheWorkspacesReadTogetherAreTheirRootsAndOneIsNone) {
  const HashIdentities identities;
  auto document = ShopScene::make();
  document.nodes.push_back(drift::core::scene::Node{"bank", "package", "", "bank", "package", "+", {}, "", {80}});
  const auto at = [&](const std::string& id) {
    for (std::size_t i = 0; i < document.nodes.size(); ++i)
      if (document.nodes[i].id == id) return std::to_string(i);
    return std::string("-");
  };
  const auto described = [&](const drift::core::scene::SceneDocument& d) {
    auto sink = SinkFactory::json(false);
    SceneDescription(d, identities).describe(*sink);
    return sink->result();
  };
  EXPECT_EQ(described(document).find("\"specs\""), std::string::npos);  // one workspace, two boxes at the top
  document.specs = {"shop"};
  EXPECT_EQ(described(document).find("\"specs\""), std::string::npos);  // one workspace named
  document.specs = {"bank", "shop", "nowhere"};
  const std::string two = described(document);
  EXPECT_NE(two.find("\"specs\":[" + at("bank") + "," + at("shop") + "]"), std::string::npos) << two;  // as read, by index; none for no node
  const std::string page = ViewerPage(identities).write(document, FormatOptions{"two"}, *SinkFactory::json(false));
  EXPECT_EQ(Packing::unpack(packAfter(page, "const PACKED='")), two);
}

/// A tool's scene, written by the core alone, is one page that carries that scene as its description says it and
/// the viewer's code packed (DS-1071).
// @verifies VER-01315-1
TEST(TestViewerPage, AToolsSceneIsWrittenAsOnePageThatCarriesIt) {
  const HashIdentities identities;
  const auto document = ShopScene::make();
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop <1>"};
  const std::string page = ViewerPage(identities).write(document, options, *sink);
  auto described = SinkFactory::json(false);
  SceneDescription(document, identities).describe(*described);
  EXPECT_EQ(Packing::unpack(packAfter(page, "const PACKED='")), described->result());
  EXPECT_NE(page.find("<title>shop &lt;1&gt;"), std::string::npos);
  EXPECT_EQ(page.find("/*SCENE*/"), std::string::npos);
  EXPECT_NE(Packing::unpack(packAfter(page, "const VIEWER='")).find("function"), std::string::npos);
  EXPECT_EQ(page.find("const DRAWINGS='"), std::string::npos);  // no drawings given: no walkthroughs' mode
  // with no mode of its own, the page copies the viewer's code and styles as they are compiled in, packing nothing for
  // them, and fills the title in when it opens, the title written as the page writes it (DS-1357)
  EXPECT_EQ(packAfter(page, "const VIEWER='"), Assets::viewerPack());
  EXPECT_EQ(packAfter(page, "const STYLE='"), Assets::stylePack());
  EXPECT_NE(page.find("const TITLE='shop &lt;1&gt;';"), std::string::npos);
  EXPECT_NE(page.find("(await inflate(VIEWER)).split('/*TITLE*/').join(TITLE)"), std::string::npos);
  const std::string quoted = ViewerPage(identities).write(document, FormatOptions{"it's a \\ shop"}, *sink);
  EXPECT_NE(quoted.find("const TITLE='it\\'s a \\\\ shop';"), std::string::npos);
}

/// A scene with a walkthrough, given its drawings, carries the walkthroughs' mode and the drawings packed (DS-470).
// @verifies VER-01315-1
TEST(TestViewerPage, ASceneWithAWalkthroughCarriesItsModeAndDrawings) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop"};
  options.drawings = {{"overview", "<svg/>"}};
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(Packing::unpack(packAfter(page, "const DRAWINGS='")), "{\"overview\":\"<svg/>\"}");
  EXPECT_NE(Packing::unpack(packAfter(page, "const VIEWER='")).find(Assets::walk()), std::string::npos);
}

/// A page given what changed carries the delta's mode after every other and the overlay packed beside the scene; a
/// page given none carries neither, and is written as it was (DS-1081).
// @verifies VER-01483-2
TEST(TestViewerPage, APageGivenADeltaCarriesItsModeAndTheOverlay) {
  const HashIdentities identities;
  auto plain = SinkFactory::json(false);
  FormatOptions options{"shop"};
  const std::string without = ViewerPage(identities).write(ShopScene::make(), options, *plain);
  EXPECT_EQ(without.find("const DELTA='"), std::string::npos);
  EXPECT_EQ(Packing::unpack(packAfter(without, "const VIEWER='")).find(Assets::delta()), std::string::npos);
  auto sink = SinkFactory::json(false);
  options.delta = "{\"marks\":[]}";
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(Packing::unpack(packAfter(page, "const DELTA='")), "{\"marks\":[]}");
  const std::string code = Packing::unpack(packAfter(page, "const VIEWER='"));
  EXPECT_NE(code.find(Assets::delta()), std::string::npos);
  EXPECT_LT(code.find("window.DS_VIEW="), code.find(Assets::delta()));
}

/// A page asked to carry the Delta tab carries the global map to start late, the delta's mode and the tab last, with
/// no lives, no overlay and no replay of its own; a page not asked carries none of them (DS-1153).
// @verifies VER-01612-1
TEST(TestViewerPage, APageAskedForTheLineCarriesTheDeltaTabLast) {
  const HashIdentities identities;
  auto plainSink = SinkFactory::json(false);
  FormatOptions options{"shop"};
  const std::string without = ViewerPage(identities).write(ShopScene::make(), options, *plainSink);
  EXPECT_EQ(Packing::unpack(packAfter(without, "const VIEWER='")).find(Assets::deltatab()), std::string::npos);
  auto sink = SinkFactory::json(false);
  options.line = true;
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  const std::string code = Packing::unpack(packAfter(page, "const VIEWER='"));
  const size_t map = code.find(Assets::globalmap()), delta = code.find(Assets::delta()), tab = code.find(Assets::deltatab());
  ASSERT_NE(tab, std::string::npos);
  ASSERT_NE(map, std::string::npos);
  ASSERT_NE(delta, std::string::npos);
  EXPECT_LT(map, delta);
  EXPECT_LT(delta, tab);
  EXPECT_EQ(code.find(Assets::film()), std::string::npos);
  EXPECT_EQ(page.find("const LIVES='"), std::string::npos);
  EXPECT_EQ(page.find("const DELTA='"), std::string::npos);
}

/// Embedded, the page is one iframe that carries it whole.
// @verifies VER-01315-1
TEST(TestViewerPage, AnEmbeddedPageIsOneFrame) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop", "", {}, true, 300};
  const std::string frame = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(frame.rfind("<iframe title=\"shop\" style=\"width:100%;height:300px", 0), 0u);
  EXPECT_NE(frame.find("srcdoc=\"&lt;!doctype html&gt;"), std::string::npos);
}

/// The files compiled in are viewer/'s, byte for byte.
// @verifies VER-01315-1
// @verifies VER-01318-1
TEST(TestViewerPage, TheCompiledInFilesAreTheViewersFiles) {
  const std::string dir = DRIFTCORE_VIEWER_DIR;
  EXPECT_EQ(Assets::page(), fileText(dir + "/scene.html"));
  EXPECT_EQ(Assets::walk(), fileText(dir + "/walkplayer.js") + fileText(dir + "/walk.js"));
  EXPECT_EQ(Assets::drawings(), fileText(dir + "/drawings.js"));
  EXPECT_EQ(Assets::globalmap(), fileText(dir + "/globalmap.js"));
  EXPECT_EQ(Assets::film(), fileText(dir + "/film.js"));
  EXPECT_EQ(Assets::delta(), fileText(dir + "/delta.js"));
  // the viewer's code and its own styles are compiled in packed as a page carries them (DS-1357): viewer/viewer.pack
  // and viewer/style.pack, the packs of what viewer/ holds now; DRIFTCORE_WRITE_FIXTURES=1 writes them anew
  const std::string code = Packing::pack(Assets::viewerCode()), style = Packing::pack(Assets::viewerStyle());
  const char* write = std::getenv("DRIFTCORE_WRITE_FIXTURES");
  if (write != nullptr && std::string(write) == "1") {
    std::ofstream(dir + "/viewer.pack", std::ios::binary) << code << "\n";
    std::ofstream(dir + "/style.pack", std::ios::binary) << style << "\n";
  }
  EXPECT_EQ(fileText(dir + "/viewer.pack"), code + "\n") << "viewer/viewer.pack is not viewer/'s code: DRIFTCORE_WRITE_FIXTURES=1 writes it";
  EXPECT_EQ(fileText(dir + "/style.pack"), style + "\n") << "viewer/style.pack is not viewer/'s styles: DRIFTCORE_WRITE_FIXTURES=1 writes it";
  EXPECT_EQ(Assets::viewerPack(), code) << "the core was built with another viewer/viewer.pack: build it again";
  EXPECT_EQ(Assets::stylePack(), style) << "the core was built with another viewer/style.pack: build it again";
  // the code is the page's script, line by line and in its order, the scene and the identities it opens on left out, the
  // title's place kept; of its lines only those that are a comment and nothing else are missing
  std::string script = Assets::page().substr(Assets::page().find("<script>", Assets::page().find("<body>")) + 8);
  script.erase(script.rfind("</script>"));
  for (const std::string cut : {"const PACKED='/*SCENE*/';", "const FOCUS=/*FOCUS*/;"}) script.erase(script.find(cut), cut.size());
  std::istringstream lines(script);
  std::string line, kept;
  int comments = 0;
  while (std::getline(lines, line)) {
    const size_t first = line.find_first_not_of(" \t");
    if (first != std::string::npos && line.compare(first, 2, "//") == 0) ++comments;
    else kept += line + "\n";
  }
  EXPECT_EQ(Assets::viewerCode(), kept);
  EXPECT_GT(comments, 100);
  EXPECT_EQ(Assets::viewerCode().find("/*SCENE*/"), std::string::npos);
  EXPECT_EQ(Assets::viewerCode().find("/*FOCUS*/"), std::string::npos);
  EXPECT_NE(Assets::viewerCode().find("/*TITLE*/"), std::string::npos);
  EXPECT_NE(Assets::page().find("<style>" + Assets::viewerStyle() + "</style>"), std::string::npos);
}

/// The scene the viewer's own tests read (tests/integration/viewer, DS-1097) is the shop as the core describes it,
/// kept in the repository so they need no build: equal to what SceneDescription writes now. DRIFTCORE_WRITE_FIXTURES=1
/// writes it anew.
// @verifies VER-01531-1
TEST(TestViewerPage, TheViewerTestsSceneIsWhatTheCoreWrites) {
  const HashIdentities identities;
  auto described = SinkFactory::json(false);
  SceneDescription(ShopScene::make(), identities).describe(*described);
  const std::string path = std::string(DRIFTCORE_SOURCE_DIR) + "/tests/fixtures/viewer/shop.scene.json";
  const char* write = std::getenv("DRIFTCORE_WRITE_FIXTURES");
  if (write != nullptr && std::string(write) == "1") std::ofstream(path, std::ios::binary) << described->result() << "\n";
  EXPECT_EQ(fileText(path), described->result() + "\n");
}

/// A page given a timeline's box lives carries them packed and the global map in its code; given none, the page is
/// the one it was (DS-1082).
// @verifies VER-01318-1
TEST(TestViewerPage, APageGivenBoxLivesCarriesTheGlobalMap) {
  const HashIdentities identities;
  auto plainSink = SinkFactory::json(false);
  FormatOptions plain{"shop"};
  const std::string before = ViewerPage(identities).write(ShopScene::make(), plain, *plainSink);
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop"};
  options.lives = shopLives();
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(Packing::unpack(packAfter(page, "const LIVES='")), shopLives());
  EXPECT_NE(Packing::unpack(packAfter(page, "const VIEWER='")).find(Assets::globalmap()), std::string::npos);
  EXPECT_EQ(before.find("const LIVES='"), std::string::npos);
  EXPECT_EQ(Packing::unpack(packAfter(before, "const VIEWER='")).find("window.dsMap"), std::string::npos);
}

/// The same page carries the replay after the map and the delta's mode it draws through after the replay, with no
/// overlay of its own (DS-1082).
// @verifies VER-01319-1
TEST(TestViewerPage, APageGivenBoxLivesCarriesTheReplayBeforeTheDeltasMode) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop"};
  options.lives = shopLives();
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  const std::string code = Packing::unpack(packAfter(page, "const VIEWER='"));
  const size_t map = code.find(Assets::globalmap()), film = code.find(Assets::film()), delta = code.find(Assets::delta());
  ASSERT_NE(map, std::string::npos);
  ASSERT_NE(film, std::string::npos);
  ASSERT_NE(delta, std::string::npos);
  EXPECT_LT(map, film);
  EXPECT_LT(film, delta);
  EXPECT_EQ(page.find("const DELTA='"), std::string::npos);
}

/// A small measured scene, as a tool hands it (DS-1334, DS-1348): a module of two units, one with a private row.
drift::core::scene::SceneDocument measuredScene() {
  drift::core::scene::SceneDocument doc;
  const auto add = [&](const std::string& id, const std::string& kind, const std::string& parent, drift::core::scene::Measures m,
                       const std::string& vis = "+") {
    drift::core::scene::Node n;
    n.id = id;
    n.kind = kind;
    n.parent = parent;
    n.label = id;
    n.visibility = vis;
    n.measures = m;
    doc.nodes.push_back(n);
  };
  add("m", "module", "", {80});
  add("m::A", "unit", "m", {100});
  add("m::A#pub", "row", "m::A", {0, 120, 40});
  add("m::A#priv", "row", "m::A", {0, 380, 60}, "-");
  add("m::B", "unit", "m", {200});
  add("m::B#x", "row", "m::B", {0, 90, 30});
  doc.placement.module = {24, 46, 24, 24, 22, 1.5, 260};
  return doc;
}

nlohmann::json describedJson(const drift::core::scene::SceneDocument& doc) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  SceneDescription(doc, identities).describe(*sink);
  return nlohmann::json::parse(sink->result());
}

nlohmann::json boxJson(const drift::core::layout::Box& b) {
  return nlohmann::json::array({std::lround(b.x), std::lround(b.y), std::lround(b.w), std::lround(b.h)});
}

/// A scene is written with the boxes the core places from its measures and profile (REQ-01728-2, DS-1334, DS-1348).
// @verifies VER-01728-2
TEST(TestViewerPage, ASceneIsWrittenWithTheBoxesTheCorePlaces) {
  const auto doc = measuredScene();
  const auto placed = drift::core::scene::Placer(doc, doc.placement).place({});
  const nlohmann::json scene = describedJson(doc);
  ASSERT_EQ(scene["nodes"].size(), doc.nodes.size());
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) EXPECT_EQ(scene["nodes"][i][7], boxJson(placed.boxes[i])) << doc.nodes[i].id;
  EXPECT_EQ(scene["world"], boxJson(placed.world));
}

/// The boxes with private members hidden are placed under hide-private, following the full ones: none wider, the
/// private row with no lean box, and the lean world the one that placement gives (REQ-01728-2, DS-1334, DS-1348).
// @verifies VER-01728-2
TEST(TestViewerPage, TheLeanBoxesFollowTheFullOnesAndAHiddenRowHasNone) {
  const auto doc = measuredScene();
  const drift::core::scene::Placer placer(doc, doc.placement);
  const auto full = placer.place({});
  const auto lean = placer.place({{"*", "hide-private", "yes"}}, &full.widths);
  const nlohmann::json scene = describedJson(doc);
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) {
    const nlohmann::json& box = scene["nodes"][i][8];
    if (doc.nodes[i].visibility == "-") {
      EXPECT_TRUE(box.is_null()) << doc.nodes[i].id;
      continue;
    }
    EXPECT_EQ(box, boxJson(lean.boxes[i])) << doc.nodes[i].id;
    EXPECT_LE(box[2].get<long>(), scene["nodes"][i][7][2].get<long>()) << doc.nodes[i].id;
  }
  EXPECT_EQ(scene["lean_world"], boxJson(lean.world));
  EXPECT_LT(lean.boxes[1].h, full.boxes[1].h);  // m::A lost its private row
}

/// A tool that sets no profile of its own still hands no box: the core places its scene with the profile's defaults,
/// every box inside the world (REQ-01728-2, DS-1348).
// @verifies VER-01728-2
TEST(TestViewerPage, ASceneWhoseToolSetsNoProfileIsPlacedWithTheDefaults) {
  auto doc = measuredScene();
  doc.placement = drift::core::scene::PlacementProfile{};
  const auto placed = drift::core::scene::Placer(doc, drift::core::scene::PlacementProfile{}).place({});
  const nlohmann::json scene = describedJson(doc);
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) {
    EXPECT_EQ(scene["nodes"][i][7], boxJson(placed.boxes[i])) << doc.nodes[i].id;
    EXPECT_GT(placed.boxes[i].w, 0) << doc.nodes[i].id;
  }
  const auto& w = placed.world;
  for (const auto& b : placed.boxes) {
    EXPECT_GE(b.x, w.x);
    EXPECT_LE(b.x + b.w, w.x + w.w + 1e-6);
  }
  EXPECT_EQ(scene["world"], boxJson(w));
}

/// The shop with its words declared (DS-1335): class a type, interface a contract, each row's kind with a notation,
/// Cart's lines with its parts and two tags, one written in the label, Cart's own role a value.
drift::core::scene::SceneDocument shopWithWords() {
  using drift::core::scene::Role;
  auto doc = ShopScene::make();
  doc.kinds = {{"class", Role::Type, "structure", ""},
               {"interface", Role::Contract, "structure", ""},
               {"package", Role::Container, "structure", ""},
               {"attribute", Role::Member, "structure", "{name}: {type}{[mult]}"},
               {"method", Role::Member, "structure", "{name}({params}){ -> type}"}};
  doc.tags = {{"abstract", false}, {"derived", true}};
  for (auto& n : doc.nodes) {
    if (n.id == "shop::Cart") n.role = Role::Value;
    if (n.id == "shop::Cart::lines") {
      n.member = drift::core::scene::Member{"lines", std::nullopt, "Line", "*", "", ""};
      n.tags = {{"abstract", ""}, {"derived", ""}};
    }
    if (n.id == "shop::Cart::total") n.member = drift::core::scene::Member{"total", std::vector<std::string>{}, "Money", "", "", ""};
  }
  return doc;
}

/// A record's columns by the names its fields give them.
int column(const nlohmann::json& scene, const std::string& record, const std::string& name) {
  const nlohmann::json& fields = scene["fields"][record];
  for (std::size_t i = 0; i < fields.size(); ++i)
    if (fields[i] == name) return static_cast<int>(i);
  return -1;
}

nlohmann::json nodeNamed(const nlohmann::json& scene, const std::string& id) {
  for (const auto& n : scene["nodes"])
    if (n[0] == id) return n;
  return nlohmann::json();
}

/// A scene that declares its words is written with each node's role, its tags and a row's parts, appended after its
/// other columns, and each link's role after the link's (REQ-01738-1).
TEST(TestViewerPage, ASceneWithKindsIsWrittenWithRolesTagsAndParts) {
  const auto doc = shopWithWords();
  const nlohmann::json scene = describedJson(doc);
  const int role = column(scene, "node", "role"), tags = column(scene, "node", "tags"), member = column(scene, "node", "member");
  ASSERT_EQ(role, 11);  // after measures, which every scene carries (DS-1348)
  EXPECT_EQ(tags, 12);
  EXPECT_EQ(member, 13);
  EXPECT_EQ(nodeNamed(scene, "shop")[role], "container");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart")[role], "value");  // its own
  EXPECT_EQ(nodeNamed(scene, "shop::Line")[role], "type");
  EXPECT_EQ(nodeNamed(scene, "shop::IPayment")[role], "contract");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::lines")[role], "member");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::lines")[tags], nlohmann::json::array({"abstract", "derived"}));
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::lines")[member], nlohmann::json::parse(R"(["lines",null,"Line","*","",""])"));
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::total")[member], nlohmann::json::parse(R"(["total",[],"Money","","",""])"));
  EXPECT_TRUE(nodeNamed(scene, "shop::Line")[member].is_null());
  EXPECT_EQ(nodeNamed(scene, "shop::Line")[tags], nlohmann::json::array());
  const int linkRole = column(scene, "link", "role");
  ASSERT_EQ(linkRole, 6);
  std::vector<std::string> roles;
  for (const auto& l : scene["links"]) roles.push_back(l[linkRole]);
  EXPECT_EQ(roles, (std::vector<std::string>{"ownership", "use", "contract", "use", "use"}));
}

/// A row with parts is written with the label the core composes, its shown tags after; a row without keeps its
/// tool's label (REQ-01738-1).
TEST(TestViewerPage, ARowWithPartsIsWrittenWithTheLabelTheCoreComposes) {
  const auto doc = shopWithWords();
  const nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::lines")[3], "lines: Line[*]  «derived»");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::total")[3], "total() -> Money");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::add")[3], "add(line: Line)");
}

/// categories is written from the kinds declared, each word with its category once, not from what the tool put there
/// (REQ-01738-1).
TEST(TestViewerPage, CategoriesAreWrittenFromTheKindsDeclared) {
  auto doc = shopWithWords();
  doc.categories = {{"shop::Cart", "logic"}};  // a node's fact in the wrong place: not written
  doc.kinds.push_back({"class", drift::core::scene::Role::Type, "structure", ""});
  doc.kinds.push_back({"enum", drift::core::scene::Role::Value, "", ""});
  const nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(scene["categories"], nlohmann::json::parse(R"({"attribute":"structure","class":"structure","interface":"structure","method":"structure","package":"structure"})"));
}

/// A scene that declares no word is written byte for byte as before, whatever its nodes carry: no column added, the
/// tool's labels and categories (REQ-01738-1).
TEST(TestViewerPage, ASceneThatDeclaresNothingIsWrittenAsBefore) {
  const auto plain = ShopScene::make();
  auto carried = shopWithWords();
  carried.kinds.clear();
  carried.tags.clear();
  for (auto& n : carried.nodes) n.tags.clear();  // a tag of no declared word would be refused
  const HashIdentities identities;
  const auto described = [&](const drift::core::scene::SceneDocument& d) {
    auto sink = SinkFactory::json(false);
    SceneDescription(d, identities).describe(*sink);
    return sink->result();
  };
  EXPECT_EQ(described(carried), described(plain));
  const nlohmann::json scene = nlohmann::json::parse(described(plain));
  EXPECT_EQ(column(scene, "node", "role"), -1);
  EXPECT_EQ(column(scene, "link", "role"), -1);
  EXPECT_EQ(scene["categories"], nlohmann::json::parse(R"({"class":"structure","interface":"structure","package":"structure"})"));
}

/// The shop with its words and a design's style block (DS-1336): Cart's private members hidden, the contract tinted,
/// a module folded that is not there, and a broken line.
drift::core::scene::SceneDocument shopWithStyles() {
  auto doc = shopWithWords();
  doc.styles = {{drift::core::scene::StyleLayer::Tool, "", 1, "role type: accent hue-1"},
                {drift::core::scene::StyleLayer::Design, "design/style.ds", 2,
                 "role contract: accent #4f8f7a\nid shop::Cart: layout table\nid shop::Gone: layout collapsed\nrole type glow\nlink owns: draw arrow"}};
  return doc;
}

/// The rules of the core's layer, which come first in every scene (DS-1337).
int coreRules() {
  return static_cast<int>(drift::core::scene::StyleSheet({{drift::core::scene::StyleLayer::Core, "core.style", 1, Assets::coreStyle()}}).rules().size());
}

/// A scene with style sources is written with them after the core's layer, the rules read, each node's and each
/// link's look by its index, and placed by those looks (REQ-01743-2).
// @verifies VER-01743-2
TEST(TestViewerPage, ASceneWithStylesIsWrittenWithItsSourcesAndLooks) {
  const auto doc = shopWithStyles();
  const nlohmann::json scene = describedJson(doc);
  ASSERT_TRUE(scene.contains("looks"));
  const nlohmann::json& looks = scene["looks"];
  const int c = coreRules();
  ASSERT_EQ(looks["sources"].size(), 3u);
  EXPECT_EQ(looks["sources"][0], nlohmann::json::array({"core", "core.style", 1, Assets::coreStyle()}));
  EXPECT_EQ(looks["sources"][1], nlohmann::json::parse(R"(["tool","",1,"role type: accent hue-1"])"));
  EXPECT_EQ(looks["sources"][2], nlohmann::json::parse(R"(["design","design/style.ds",2,
    "role contract: accent #4f8f7a\nid shop::Cart: layout table\nid shop::Gone: layout collapsed\nrole type glow\nlink owns: draw arrow"])"));
  EXPECT_EQ(looks["rules"][0][0], "core");
  EXPECT_EQ(looks["rules"][c], nlohmann::json::parse(R"(["tool","",1,"role type"])"));
  EXPECT_EQ(looks["rules"][c + 1], nlohmann::json::parse(R"(["design","design/style.ds",2,"role contract"])"));
  const int look = column(scene, "node", "look");
  ASSERT_EQ(look, 14);  // after role, tags and member (DS-1335)
  const auto property = [&](const std::string& id, const std::string& p) -> nlohmann::json {
    for (const auto& v : looks["sets"][nodeNamed(scene, id)[look].get<int>()])
      if (v[0] == p) return v;
    return nlohmann::json();
  };
  EXPECT_EQ(property("shop::IPayment", "accent"), nlohmann::json::array({"accent", "#4f8f7a", c + 1, -1}));
  EXPECT_EQ(property("shop::Line", "accent"), nlohmann::json::array({"accent", "hue-1", c, -1}));
  EXPECT_EQ(property("shop::Cart", "layout"), nlohmann::json::array({"layout", "table", c + 2, -1}));
  EXPECT_EQ(property("shop::Line", "letter"), nlohmann::json::array({"letter", "T", 0, -1}));  // the core's, by its role
  const int linkLook = column(scene, "link", "look");
  ASSERT_EQ(linkLook, 7);
  const auto& owns = scene["links"][0];  // the shop's first link, Cart owns its lines
  ASSERT_EQ(owns[2], "owns");
  const nlohmann::json& ownsLook = looks["sets"][owns[linkLook].get<int>()];
  EXPECT_NE(std::find(ownsLook.begin(), ownsLook.end(), nlohmann::json::array({"draw", "arrow", c + 4, -1})), ownsLook.end());
  // Cart laid out as a table: its first row one header row lower than without the style
  const nlohmann::json plain = describedJson(shopWithWords());
  const auto y = [&](const nlohmann::json& s, const std::string& id) { return nodeNamed(s, id)[7][1].get<long>(); };
  EXPECT_GT(y(scene, "shop::Cart::lines") - y(scene, "shop::Cart"), y(plain, "shop::Cart::lines") - y(plain, "shop::Cart"));
}

/// Nodes that resolve alike share one look, written once; the first look is the empty one (REQ-01743-2).
// @verifies VER-01743-2
TEST(TestViewerPage, EachDistinctLookIsWrittenOnce) {
  const nlohmann::json scene = describedJson(shopWithStyles());
  const nlohmann::json& sets = scene["looks"]["sets"];
  EXPECT_EQ(sets[0], nlohmann::json::array());
  for (std::size_t i = 0; i < sets.size(); ++i)
    for (std::size_t j = i + 1; j < sets.size(); ++j) EXPECT_NE(sets[i], sets[j]);
  const int look = column(scene, "node", "look");
  EXPECT_EQ(nodeNamed(scene, "shop::Line")[look], nodeNamed(scene, "shop::Money")[look]);
  std::set<int> used;
  for (const auto& n : scene["nodes"]) used.insert(n[look].get<int>());
  EXPECT_LT(used.size(), scene["nodes"].size());
}

/// The rules the sheet could not read and the rules that match nothing are written with the looks, and the tool is
/// given them as warnings with where they are written; a rule of the core's layer that matches nothing is none
/// (REQ-01743-2).
// @verifies VER-01743-2
TEST(TestViewerPage, ProblemsAndRulesThatMatchNothingAreWritten) {
  const auto doc = shopWithStyles();
  const nlohmann::json scene = describedJson(doc);
  ASSERT_EQ(scene["looks"]["problems"].size(), 1u);
  EXPECT_EQ(scene["looks"]["problems"][0][0], "design/style.ds");
  EXPECT_EQ(scene["looks"]["problems"][0][1], 5);
  EXPECT_EQ(scene["looks"]["unmatched"], nlohmann::json::array({coreRules() + 3}));  // id shop::Gone
  const HashIdentities identities;
  const auto warnings = SceneDescription(doc, identities).warnings();
  ASSERT_EQ(warnings.size(), 2u);
  EXPECT_EQ(warnings[0].line, 5);
  EXPECT_EQ(warnings[1].file, "design/style.ds");
  EXPECT_EQ(warnings[1].line, 4);
  EXPECT_EQ(warnings[1].message, "the rule \"id shop::Gone\" matches nothing");
}

/// A scene whose tool and design hand no style source carries the core's layer, its looks and a look column, and no
/// warning: a rule of the core's that matches nothing is none (REQ-01743-2).
// @verifies VER-01743-2
TEST(TestViewerPage, ASceneWithNoStyleOfItsOwnCarriesTheCoresLayer) {
  const nlohmann::json scene = describedJson(shopWithWords());
  ASSERT_TRUE(scene.contains("looks"));
  EXPECT_EQ(scene["looks"]["sources"], nlohmann::json::array({nlohmann::json::array({"core", "core.style", 1, Assets::coreStyle()})}));
  EXPECT_NE(column(scene, "node", "look"), -1);
  EXPECT_NE(column(scene, "link", "look"), -1);
  EXPECT_EQ(scene["looks"]["unmatched"], nlohmann::json::array());
  // the relation kinds' looks as the sink takes a record's fields, in byte order: * first, then by name
  auto sink = SinkFactory::json(false);
  const HashIdentities identities;
  const auto doc = shopWithWords();
  SceneDescription(doc, identities).describe(*sink);
  const std::string raw = sink->result();
  const auto at = [&](const std::string& field) { return raw.find("\"" + field + "\":", raw.find("\"kinds\":{")); };
  EXPECT_NE(raw.find("\"kinds\":{\"*\":"), std::string::npos);
  EXPECT_LT(at("breaks"), at("calls"));
  EXPECT_LT(at("inherits"), at("owns"));
  EXPECT_LT(at("refs"), at("uses"));
  EXPECT_TRUE(SceneDescription(doc, identities).warnings().empty());
}

/// A scene whose tool says the boxes a rule applies to writes them with the rule, by index, each with the box it has it
/// from, beside the rule's level and whether a box holds it; a box the scene does not hold is left out (REQ-01778-1).
// @verifies VER-01778-1
TEST(TestViewerPage, ARuleIsWrittenWithTheBoxesItAppliesTo) {
  auto doc = shopWithWords();
  drift::core::scene::RuleView rule;
  rule.id = "R";
  rule.kind = "rule";
  rule.level = "warning";
  rule.held = true;
  rule.applies = {{"shop::Cart", ""}, {"shop::Line", "shop::Cart"}, {"shop::Gone", ""}};
  doc.rules = {rule, {}};
  const nlohmann::json scene = describedJson(doc);
  const auto at = [&](const std::string& id) {
    for (std::size_t i = 0; i < scene["nodes"].size(); ++i)
      if (scene["nodes"][i][0] == id) return static_cast<int>(i);
    return -1;
  };
  const nlohmann::json expected = {{at("shop::Cart"), -1}, {at("shop::Line"), at("shop::Cart")}};
  EXPECT_EQ(scene["rules"][0][column(scene, "rule", "applies")], expected);
  EXPECT_EQ(scene["rules"][0][column(scene, "rule", "level")], "warning");
  EXPECT_EQ(scene["rules"][0][column(scene, "rule", "held")], true);
  EXPECT_EQ(scene["rules"][1][column(scene, "rule", "applies")], nlohmann::json::array());
}

/// A scene with a diagnostic says of each of its rules whether it was decided; one with none has no such column
/// (REQ-01789-1).
// @verifies VER-01789-1
TEST(TestViewerPage, ASceneWithADiagnosticSaysWhatWasDecided) {
  auto doc = shopWithWords();
  drift::core::scene::RuleView rule;
  rule.kind = "rule";
  doc.rules = {rule};
  EXPECT_EQ(column(describedJson(doc), "rule", "decided"), -1);
  drift::core::scene::RuleView diagnostic;
  diagnostic.kind = "diagnostic";
  diagnostic.decided = false;
  doc.rules.push_back(diagnostic);
  const nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(scene["rules"][0][column(scene, "rule", "decided")], true);
  EXPECT_EQ(scene["rules"][1][column(scene, "rule", "decided")], false);
  EXPECT_EQ(scene["rules"][1].size(), scene["fields"]["rule"].size());
}

/// A rule carries what its tool says of it while nothing breaks it, only in a scene where one does (REQ-01826-1).
// @verifies VER-01826-1
TEST(TestViewerPage, ARuleCarriesTheToolsWordForItsState) {
  auto doc = shopWithWords();
  drift::core::scene::RuleView rule, said;
  doc.rules = {rule};
  EXPECT_EQ(column(describedJson(doc), "rule", "state"), -1);
  said.state = "told at the counter";
  doc.rules.push_back(said);
  const nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(scene["rules"][0][column(scene, "rule", "state")], "");
  EXPECT_EQ(scene["rules"][1][column(scene, "rule", "state")], "told at the counter");
  EXPECT_EQ(scene["rules"][1].size(), scene["fields"]["rule"].size());
}

/// A scene no rule of which says where it applies is written as it was: no column more (REQ-01778-1).
// @verifies VER-01778-1
// @verifies VER-01789-1
TEST(TestViewerPage, ASceneWhoseRulesSayNoBoxIsWrittenAsItWas) {
  auto doc = shopWithWords();
  drift::core::scene::RuleView rule;
  rule.id = "R";
  rule.level = "error";
  doc.rules = {rule};
  const nlohmann::json scene = describedJson(doc);
  for (const char* name : {"level", "held", "applies"}) EXPECT_EQ(column(scene, "rule", name), -1) << name;
  EXPECT_EQ(scene["rules"][0].size(), scene["fields"]["rule"].size());
}

/// The tags the reader filters by are written, each a mark or a group with its title; without one, nothing is (DS-1377).
// @verifies VER-01796-1
TEST(TestViewerPage, ATagDeclaredAsAFilterIsWrittenForTheReader) {
  using drift::core::scene::TagFilter;
  auto doc = shopWithWords();
  const nlohmann::json before = describedJson(doc);
  EXPECT_FALSE(before.contains("filters"));
  EXPECT_FALSE(before["fields"].contains("filter"));
  doc.tags.push_back({"main", false, TagFilter::Mark, "main types"});
  doc.tags.push_back({"sales", false, TagFilter::Group, "what is sold"});
  nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(scene["fields"]["filter"], nlohmann::json::array({"word", "title", "mark"}));
  EXPECT_EQ(scene["filters"], nlohmann::json::parse(R"([["main","main types",true],["sales","what is sold",false]])"));
  // nothing else of the scene changes
  scene.erase("filters");
  scene["fields"].erase("filter");
  EXPECT_EQ(scene, before);
}

/// The reader's page is written as its tool declares it, its lists' and perspectives' columns named, and a scene that
/// declares none is written without it (REQ-01826-1).
// @verifies VER-01826-1
TEST(TestViewerPage, TheDeclarationOfTheReadersPageIsWrittenAsTheToolGivesIt) {
  using drift::core::scene::Draws;
  using drift::core::scene::ListKeep;
  using drift::core::scene::ListOf;
  auto doc = shopWithWords();
  const nlohmann::json before = describedJson(doc);
  EXPECT_FALSE(before.contains("view"));
  for (const char* record : {"list", "perspective"}) EXPECT_FALSE(before["fields"].contains(record)) << record;
  drift::core::scene::SceneView view;
  view.tool = "Shop";
  view.perspectives = {{"stock", "stock", "what there is"}, {"checks", "checks", "what is checked", Draws::Rules, "alarms"}};
  view.buttons = {{"list", "alarms", "every alarm", Draws::Boxes, "alarms"}};
  view.panels = {{"alarms", "alarms", "bad", ListOf::Rules, {"diagnostic"}, "on the stock", "shared:", "", {{"all"}, {"quiet", ListKeep::Unlinked}}, true}};
  view.card = {{"in", "inside", "hue-1"}};
  view.counts = {{"n", "GOODS", "hue-1", ListOf::Contents, {}, "", "", "alarms"}};
  view.large = 1;
  view.links = true;
  view.relations = {"owns"};
  view.words = {{"rows", "fields"}, {"boxes", "goods"}};
  doc.view = view;
  nlohmann::json scene = describedJson(doc);
  EXPECT_EQ(scene["fields"]["list"], nlohmann::json::array({"name", "title", "color", "of", "kinds", "note", "folded", "opens", "filters", "lines", "sought", "accent"}));
  EXPECT_EQ(scene["fields"]["perspective"], nlohmann::json::array({"name", "title", "help", "draws", "opens"}));
  EXPECT_EQ(scene["view"], nlohmann::json::parse(R"({"buttons":[["list","alarms","every alarm","boxes","alarms"]],
    "card":[["in","inside","hue-1","contents",[],"","","",[],false,true,""]],
    "counts":[["n","GOODS","hue-1","contents",[],"","","alarms",[],false,true,""]],"large":1,"links":true,
    "panels":[["alarms","alarms","bad","rules",["diagnostic"],"on the stock","shared:","",[["all","all"],["quiet","unlinked"]],true,true,""]],
    "perspectives":[["stock","stock","what there is","boxes",""],["checks","checks","what is checked","rules","alarms"]],
    "relations":["owns"],"tool":"Shop","words":{"boxes":"goods","rows":"fields"}})"));
  scene.erase("view");  // nothing else of the scene changes: a panel of rules names no artefact class
  for (const char* record : {"list", "perspective"}) scene["fields"].erase(record);
  EXPECT_EQ(scene, before);
}

/// A row inherited says its box, by its place among the nodes; a scene without one has no such column (DS-1377).
// @verifies VER-01797-1
TEST(TestViewerPage, ARowSaysTheBoxItIsInheritedFrom) {
  auto doc = shopWithWords();
  EXPECT_EQ(column(describedJson(doc), "node", "from"), -1);
  for (auto& n : doc.nodes)
    if (n.id == "shop::Cart::total") n.from = "shop::Line";
  const nlohmann::json scene = describedJson(doc);
  const int from = column(scene, "node", "from");
  ASSERT_EQ(from, static_cast<int>(scene["fields"]["node"].size()) - 1);
  const int origin = nodeNamed(scene, "shop::Cart::total")[from].get<int>();
  EXPECT_EQ(scene["nodes"][origin][0], "shop::Line");
  EXPECT_EQ(nodeNamed(scene, "shop::Cart::lines")[from], -1);
}

}  // namespace
