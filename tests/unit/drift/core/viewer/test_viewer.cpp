#include <gtest/gtest.h>

#include <string>

#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/format/Format.hpp"
#include "drift/core/scene/SceneDocument.hpp"
#include "drift/core/viewer/Assets.hpp"
#include "drift/core/viewer/SceneDescription.hpp"
#include "drift/core/viewer/ViewerPage.hpp"
#include "viewer/ShopScene.hpp"

namespace {

using drift::core::emit::SinkFactory;
using drift::core::scene::SceneDocument;
using drift::core::testing::HashIdentities;
using drift::core::viewer::Assets;
using drift::core::viewer::SceneDescription;
using drift::core::viewer::ViewerPage;

/// The page holds the four places a scene fills; the walkthroughs' mode and the drawings are code.
TEST(TestAssets, ThePageHoldsThePlacesASceneFills) {
  for (const char* mark : {"/*SCENE*/", "/*TITLE*/", "/*CSS*/", "/*FOCUS*/"}) EXPECT_NE(Assets::page().find(mark), std::string::npos) << mark;
  EXPECT_FALSE(Assets::walk().empty());
  EXPECT_FALSE(Assets::drawings().empty());
}

/// A link's sequence is named by the behaviour it is, its scenario's when it has one, through the identities lent.
TEST(TestSceneDescription, ALinksSequencesAreTheBehavioursTheyAre) {
  const HashIdentities identities;
  SceneDocument document;
  document.nodes = {{"a", "unit", "", "a", "class", "+", {}}, {"b", "unit", "", "b", "class", "+", {}}};
  document.behaviours = {{"a", "a", "", {}}, {"a / late", "a", "late", {}}};
  document.links = {{"a", "b", "calls", 1, "", {"a#seq/late", "a#seq", "nowhere#seq"}}};
  auto sink = SinkFactory::json(false);
  const SceneDescription description(document, identities);
  description.describe(*sink);
  EXPECT_EQ(description.name(), "scene");
  EXPECT_NE(sink->result().find("\"links\":[[0,1,\"calls\",1,\"\",[1,0],"), std::string::npos) << sink->result();
}

/// A node's language comes after its boxes and before its measures, the column DS-1349 appended, and its look after
/// them (DS-1337), so a reader that decodes by the fields' names reads it or ignores it; one with none says ""
/// (DS-1264, DS-1348).
TEST(TestSceneDescription, ANodesLanguageComesBeforeItsMeasures) {
  const HashIdentities identities;
  SceneDocument document;
  document.nodes = {{"a", "unit", "", "a", "class", "+", {}, "python", {100}}, {"b", "row", "a", "b", "method", "+", {}, "", {0, 60, 20}}};
  auto sink = SinkFactory::json(false);
  SceneDescription(document, identities).describe(*sink);
  const std::string scene = sink->result();
  EXPECT_NE(scene.find("\"node\":[\"id\",\"kind\",\"parent\",\"label\",\"stereotype\",\"visibility\",\"requirements\",\"full\",\"lean\",\"language\",\"measures\",\"look\"]"), std::string::npos) << scene;
  EXPECT_NE(scene.find("],\"python\",[100.0,0.0,0.0,-1.0],"), std::string::npos) << scene;
  EXPECT_NE(scene.find("],\"\",[0.0,60.0,20.0,-1.0],"), std::string::npos) << scene;
  EXPECT_NE(scene.find("\"version\":2"), std::string::npos) << scene;
}

/// The page is the "html" format, titled with its markup escaped.
TEST(TestViewerPage, ThePageIsTheHtmlFormatTitledEscaped) {
  const HashIdentities identities;
  const ViewerPage page(identities);
  auto sink = SinkFactory::json(false);
  EXPECT_EQ(page.name(), "html");
  const std::string written = page.write(SceneDocument{}, drift::core::format::FormatOptions{"a&b"}, *sink);
  EXPECT_NE(written.find("<title>a&amp;b"), std::string::npos);
}

}  // namespace
