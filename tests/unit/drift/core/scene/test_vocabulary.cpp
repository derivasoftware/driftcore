#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/scene/Vocabulary.hpp"

namespace {

using drift::core::scene::Member;
using drift::core::scene::Node;
using drift::core::scene::Role;
using drift::core::scene::SceneDocument;
using drift::core::scene::Vocabulary;

/// A row of one kind with the parts given, as a tool of the tests' own writes it (DS-1335).
Node row(const std::string& stereotype, const Member& m, const std::string& vis = "") {
  Node n;
  n.id = "u::" + m.name;
  n.kind = "row";
  n.stereotype = stereotype;
  n.visibility = vis;
  n.member = m;
  return n;
}

TEST(TestVocabulary, AnEmptyDocumentGivesTheNodeKindsRolesAndTheCoresNotation) {
  const Vocabulary words(SceneDocument{});
  Node box;
  box.kind = "module";
  EXPECT_EQ(words.role(box), Role::Container);
  Member m;
  m.name = "x";
  m.type = "int";
  EXPECT_EQ(words.label(row("field", m, "+")), "+ x: int");
  EXPECT_EQ(Vocabulary::coreNotation(), "{vis }{name}{(params)}{: type}{ [mult]}{ = default}{  detail}");
}

TEST(TestVocabulary, TextOutsideAGroupIsWrittenAsItIsAndEveryPartHasItsGroup) {
  SceneDocument doc;
  doc.kinds = {{"all", Role::Member, "", "<{vis}|{name}|{params}|{type}|{mult}|{default}|{detail}>"}};
  const Vocabulary words(doc);
  Member m{"n", std::vector<std::string>{"a", "b"}, "T", "1", "0", "d"};
  EXPECT_EQ(words.label(row("all", m, "-")), "<-|n|a, b|T|1|0|d>");
  EXPECT_EQ(words.label(row("all", Member{})), "<||||||>");
}

TEST(TestVocabulary, AWordDeclaredTheSameWayTwiceIsOneWord) {
  SceneDocument doc;
  doc.kinds = {{"k", Role::Value, "c", ""}, {"k", Role::Value, "c", ""}};
  doc.tags = {{"t", true}, {"t", true}};
  EXPECT_NO_THROW(Vocabulary{doc});
}

TEST(TestVocabulary, ABraceThatClosesNoGroupIsRefused) {
  SceneDocument doc;
  doc.kinds = {{"k", Role::Member, "", "{name{type}}"}};
  EXPECT_THROW(Vocabulary{doc}, std::invalid_argument);
}

}  // namespace
