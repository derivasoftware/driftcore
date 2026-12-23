// @verifies VER-00435-1
#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A class box whose one section holds members, each line written with or without a visibility mark, some with blanks
/// before it. The words are the test's own: driftcore knows no language.
const char* const kMembers = R"J({"ir": 1, "title": "members", "kind": "class",
  "nodes": [{"id": "c", "kind": "class", "label": "Cart", "sectionKinds": ["members"],
             "sections": [["+ run(model: Model) -> Report", "- cache: Map", "# area: int", "~ inner()",
                           "   + lead: int", "plain line"]]}],
  "edges": []})J";

/// A member line drawn as text (REQ-00375-1): its mark first, then the text after it.
class TestMemberLines : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation_;
  void SetUp() override { notation_.members("members"); }
  std::string drawn() const {
    return drift::core::render::Text(theme_, notation_).render(drift::core::render::IrDocument::parse(kMembers), false);
  }
};

TEST_F(TestMemberLines, EachMarkIsDrawnBeforeItsMember) {
  const std::string text = drawn();
  for (const char* line : {"+ run(model: Model) -> Report", "- cache: Map", "# area: int", "~ inner()", "plain line"})
    EXPECT_NE(text.find(line), std::string::npos) << line << "\n" << text;
}

TEST_F(TestMemberLines, TheBlanksBeforeAMarkAreNotDrawn) {
  const std::string text = drawn();
  EXPECT_NE(text.find("+ lead: int"), std::string::npos) << text;
  EXPECT_EQ(text.find("   + lead: int"), std::string::npos) << text;
}

}  // namespace
