#include <gtest/gtest.h>
#include <pthread.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A member line drawn as SVG whatever its length (REQ-00783-1).
class TestLongMemberLines : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation_;
  std::string line_;
  std::string drawn_;
  void SetUp() override { notation_.members("members"); }

  static void* draw(void* self) {
    auto& t = *static_cast<TestLongMemberLines*>(self);
    const std::string doc = R"J({"ir": 1, "title": "long", "kind": "class", "nodes": [{"id": "c", "kind": "class", "label": "C",
      "sectionKinds": ["members"], "sections": [[")J" + t.line_ + R"J("]]}], "edges": []})J";
    t.drawn_ = drift::core::render::Svg(t.theme_, t.notation_).render(drift::core::render::IrDocument::parse(doc));
    return nullptr;
  }

  /// The line drawn on a thread with a stack of one megabyte, an eighth of what a program has.
  std::string onASmallStack(const std::string& line) {
    line_ = line;
    drawn_.clear();
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, std::size_t{1024} * 1024);
    pthread_t worker;
    EXPECT_EQ(pthread_create(&worker, &attributes, draw, this), 0);
    pthread_join(worker, nullptr);
    pthread_attr_destroy(&attributes);
    return drawn_;
  }
};

TEST_F(TestLongMemberLines, ALongLineIsDrawnOnASmallStack) {
  const std::string name(200000, 'x');
  EXPECT_NE(onASmallStack("+ run(" + name + ": int) -> T").find(name), std::string::npos);
  EXPECT_NE(onASmallStack("- " + name + ": int = 0").find(name), std::string::npos);
}

}  // namespace
