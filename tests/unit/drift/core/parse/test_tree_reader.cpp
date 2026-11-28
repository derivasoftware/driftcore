#include <gtest/gtest.h>

#include <cstring>

#include "sketch/Language.hpp"
#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/TreeReader.hpp"

namespace {

using drift::core::parse::TreeReader;

/// The syntax tree of one parsed file, read (DS-354): what binding asks of a node, with no model.
class TestTreeReader : public ::testing::Test {
 protected:
  drift::core::parse::Parser parser{sketch::language()};
  drift::core::parse::ParsedFile file = parser.parseText("a.sk", "group p {\n  group m {\n    box A : B, C {\n    }\n  }\n}\n");
  TreeReader reader{file};

  /// The first node of `type` under `node`, depth first.
  static TSNode find(TSNode node, const char* type) {
    if (TreeReader::is(node, type)) return node;
    for (uint32_t i = 0; i < ts_node_named_child_count(node); ++i) {
      const TSNode found = find(ts_node_named_child(node, i), type);
      if (!ts_node_is_null(found)) return found;
    }
    return TSNode{};
  }
};

TEST_F(TestTreeReader, ANodeIsKnownByItsTypeAndItsFieldsAreRead) {
  const TSNode cls = find(reader.root(), "box");
  ASSERT_FALSE(ts_node_is_null(cls));
  EXPECT_TRUE(TreeReader::is(cls, "box"));
  EXPECT_FALSE(TreeReader::is(cls, "group"));
  EXPECT_EQ(reader.fieldText(cls, sketch::Field::name), "A");
  EXPECT_EQ(reader.fieldText(cls, sketch::Field::kind), "");  // a field the node lacks reads as nothing
  EXPECT_TRUE(ts_node_is_null(reader.child(cls, sketch::Field::kind)));
}

/// One file read: the text a node of its tree spans is the text written there; the file is data, the reader reads it
/// (DS-374).
TEST(TestTreeReaderText, ANodeSpansTheTextWrittenThere) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("a.sk", "group shop {\n  group till {\n  }\n}\n");
  ASSERT_FALSE(file.hasSyntaxErrors);
  const TreeReader reader(file);
  EXPECT_EQ(reader.textOf(reader.root()), file.text);
  const TSNode group = ts_node_named_child(reader.root(), 0);
  EXPECT_EQ(reader.textOf(group).rfind("group shop {", 0), 0u);
}

/// The reader reads with the grammar its file was parsed with, which the tree carries (DS-374).
TEST_F(TestTreeReader, TheGrammarIsTheOneTheFileWasParsedWith) { EXPECT_EQ(&reader.language(), &parser.language()); }

TEST_F(TestTreeReader, EveryFieldIsAFieldOfTheGrammarByItsName) {
  const TSLanguage* language = &parser.language();
  const uint32_t count = ts_language_field_count(language);
  EXPECT_EQ(static_cast<uint32_t>(sketch::Field::value) + 1, count);  // every field of the grammar, none more
  for (uint32_t i = 0; i < count; ++i) {
    const char* name = sketch::nameOf(static_cast<sketch::Field>(i));
    EXPECT_NE(ts_language_field_id_for_name(language, name, static_cast<uint32_t>(std::strlen(name))), 0) << name;
  }
  EXPECT_STREQ(sketch::nameOf(sketch::Field::base), "base");
  EXPECT_STREQ(sketch::nameOf(sketch::Field::value), "value");
}

TEST_F(TestTreeReader, AFieldThatRepeatsGivesEveryChild) {
  const TSNode cls = find(reader.root(), "box");
  std::vector<std::string> bases;
  for (const TSNode base : reader.childrenNamed(cls, sketch::Field::base)) bases.push_back(reader.textOf(base));
  EXPECT_EQ(bases, (std::vector<std::string>{"B", "C"}));
}

TEST_F(TestTreeReader, ANodeSaysWhereItIsWrittenFromOne) {
  const drift::core::parse::Span span = reader.spanOf(find(reader.root(), "box"));
  EXPECT_EQ(reader.file().path, "a.sk");
  EXPECT_EQ(span.line, 3);
  EXPECT_EQ(span.column, 5);
  EXPECT_EQ(span.endLine, 4);
}

}  // namespace
