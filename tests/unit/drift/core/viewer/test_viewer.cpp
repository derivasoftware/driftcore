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
  document.nodes = {{"a", "unit", "", "a", "class", "+", {}, {}, false, {}}, {"b", "unit", "", "b", "class", "+", {}, {}, false, {}}};
  document.behaviours = {{"a", "a", "", {}}, {"a / late", "a", "late", {}}};
  document.links = {{"a", "b", "calls", 1, "", {"a#seq/late", "a#seq", "nowhere#seq"}}};
  auto sink = SinkFactory::json(false);
  const SceneDescription description(document, identities);
  description.describe(*sink);
  EXPECT_EQ(description.name(), "scene");
  EXPECT_NE(sink->result().find("\"links\":[[0,1,\"calls\",1,\"\",[1,0]]]"), std::string::npos) << sink->result();
}

/// A node's language is the last of its columns, appended, so a reader that decodes by the fields' names reads it or
/// ignores it; one with none says "" (DS-1264).
TEST(TestSceneDescription, ANodesLanguageIsItsLastColumn) {
  const HashIdentities identities;
  SceneDocument document;
  document.nodes = {{"a", "unit", "", "a", "class", "+", {}, {}, false, {}, "python"}, {"b", "row", "a", "b", "method", "+", {}, {}, false, {}}};
  auto sink = SinkFactory::json(false);
  SceneDescription(document, identities).describe(*sink);
  const std::string scene = sink->result();
  EXPECT_NE(scene.find("\"node\":[\"id\",\"kind\",\"parent\",\"label\",\"stereotype\",\"visibility\",\"requirements\",\"full\",\"lean\",\"language\"]"), std::string::npos) << scene;
  EXPECT_NE(scene.find(",null,\"python\"]"), std::string::npos) << scene;
  EXPECT_NE(scene.find(",null,\"\"]"), std::string::npos) << scene;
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
