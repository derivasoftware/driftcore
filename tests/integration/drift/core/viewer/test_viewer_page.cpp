#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/format/Format.hpp"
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

/// A tool's scene, written by the core alone, is one page that carries that scene as its description says it and
/// the viewer's code packed (DS-1071).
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
}

/// A scene with a walkthrough, given its drawings, carries the walkthroughs' mode and the drawings packed (DS-470).
TEST(TestViewerPage, ASceneWithAWalkthroughCarriesItsModeAndDrawings) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop"};
  options.drawings = {{"overview", "<svg/>"}};
  const std::string page = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(Packing::unpack(packAfter(page, "const DRAWINGS='")), "{\"overview\":\"<svg/>\"}");
  EXPECT_NE(Packing::unpack(packAfter(page, "const VIEWER='")).find(Assets::walk()), std::string::npos);
}

/// Embedded, the page is one iframe that carries it whole.
TEST(TestViewerPage, AnEmbeddedPageIsOneFrame) {
  const HashIdentities identities;
  auto sink = SinkFactory::json(false);
  FormatOptions options{"shop", "", {}, true, 300};
  const std::string frame = ViewerPage(identities).write(ShopScene::make(), options, *sink);
  EXPECT_EQ(frame.rfind("<iframe title=\"shop · DriftSpec\" style=\"width:100%;height:300px", 0), 0u);
  EXPECT_NE(frame.find("srcdoc=\"&lt;!doctype html&gt;"), std::string::npos);
}

/// The files compiled in are viewer/'s, byte for byte.
TEST(TestViewerPage, TheCompiledInFilesAreTheViewersFiles) {
  const std::string dir = DRIFTCORE_VIEWER_DIR;
  EXPECT_EQ(Assets::page(), fileText(dir + "/scene.html"));
  EXPECT_EQ(Assets::walk(), fileText(dir + "/walkplayer.js") + fileText(dir + "/walk.js"));
  EXPECT_EQ(Assets::drawings(), fileText(dir + "/drawings.js"));
}

}  // namespace
