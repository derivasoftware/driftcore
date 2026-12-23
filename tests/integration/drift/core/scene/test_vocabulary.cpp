// @verifies VER-01737-1
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/scene/Vocabulary.hpp"

namespace {

using drift::core::scene::Link;
using drift::core::scene::Member;
using drift::core::scene::Node;
using drift::core::scene::Role;
using drift::core::scene::SceneDocument;
using drift::core::scene::SceneKind;
using drift::core::scene::SceneTag;
using drift::core::scene::Tag;
using drift::core::scene::Vocabulary;

/// The words a scene declares (DS-1335): a tool of the tests' own declares two box words, two row words with their
/// notations, and three tags, one written in the label and one with a value; the core knows none of them.
class TestVocabulary : public ::testing::Test {
 protected:
  SceneDocument doc;

  TestVocabulary() {
    doc.kinds = {{"record", Role::Value, "structure", ""},
                 {"protocol", Role::Contract, "structure", ""},
                 {"op", Role::Member, "", "{vis }{name}({params}){ → type}"},
                 {"link", Role::Member, "", "{name} -> {type} [{mult}]{ : detail}"}};
    doc.tags = {{"abstract", false}, {"derived", true}, {"layer", true}};
  }

  static Node node(const std::string& id, const std::string& kind, const std::string& stereotype) {
    Node n;
    n.id = id;
    n.kind = kind;
    n.stereotype = stereotype;
    return n;
  }

  static Node row(const std::string& stereotype, Member m, const std::string& visibility = "+", std::vector<Tag> tags = {}) {
    Node n = node("u::" + m.name, "row", stereotype);
    n.label = "as the tool wrote it";
    n.visibility = visibility;
    n.member = std::move(m);
    n.tags = std::move(tags);
    return n;
  }
};

/// A node's role is its own when its tool gives one, else the one its kind is declared with, else its node kind's
/// (REQ-01735-1).
// @verifies VER-01735-1
TEST_F(TestVocabulary, ANodeTakesItsOwnRoleElseItsKindsElseItsNodeKinds) {
  const Vocabulary words(doc);
  EXPECT_EQ(words.role(node("a", "unit", "record")), Role::Value);
  EXPECT_EQ(words.role(node("b", "unit", "protocol")), Role::Contract);
  Node own = node("c", "unit", "record");
  own.role = Role::Function;
  EXPECT_EQ(words.role(own), Role::Function);
  EXPECT_EQ(words.role(node("p", "package", "pkg")), Role::Container);
  EXPECT_EQ(words.role(node("m", "module", "mod")), Role::Container);
  EXPECT_EQ(words.role(node("i", "interface", "port")), Role::Contract);
  EXPECT_EQ(words.role(node("u", "unit", "thing")), Role::Type);
  EXPECT_EQ(words.role(node("r", "row", "field")), Role::Member);
  for (const Role r : {Role::Container, Role::Contract, Role::Type, Role::Value, Role::Function, Role::Member})
    EXPECT_EQ(Vocabulary::named(Vocabulary::word(r)), r);
  EXPECT_EQ(Vocabulary::word(Role::Function), "function");
}

/// A link's role is the core's, from its kind (REQ-01735-1).
// @verifies VER-01735-1
TEST_F(TestVocabulary, ALinkTakesTheRoleOfItsKind) {
  const auto roleOf = [](const std::string& kind) { return Vocabulary::role(Link{"a", "b", kind, 1, "", {}}); };
  EXPECT_EQ(roleOf("inherits"), "hierarchy");
  EXPECT_EQ(roleOf("realises"), "contract");
  EXPECT_EQ(roleOf("owns"), "ownership");
  for (const char* use : {"shares", "refs", "uses", "calls"}) EXPECT_EQ(roleOf(use), "use") << use;
  EXPECT_EQ(roleOf("tunnels"), "");
}

/// A word declared twice the same way is one word; another way, or a role the core does not define, is refused naming
/// it (REQ-01735-1).
// @verifies VER-01735-1
TEST_F(TestVocabulary, AKindDeclaredTwoWaysOrWithAnUnknownRoleIsRefused) {
  doc.kinds.push_back({"record", Role::Value, "structure", ""});
  EXPECT_NO_THROW(Vocabulary{doc});
  doc.kinds.push_back({"record", Role::Type, "structure", ""});
  try {
    Vocabulary{doc};
    FAIL() << "a kind declared two ways";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find("'record'"), std::string::npos) << e.what();
  }
  try {
    Vocabulary::named("gadget");
    FAIL() << "an unknown role";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find("'gadget'"), std::string::npos) << e.what();
  }
}

/// A node keeps the tags its tool gives it, in that order, each with its value (REQ-01736-1).
// @verifies VER-01736-1
TEST_F(TestVocabulary, ANodeKeepsItsTagsInOrderWithTheirValues) {
  Node n = node("u", "unit", "record");
  n.tags = {{"layer", "core"}, {"abstract", ""}};
  doc.nodes.push_back(n);
  EXPECT_NO_THROW(Vocabulary{doc});
  ASSERT_EQ(doc.nodes[0].tags.size(), 2U);
  EXPECT_EQ(doc.nodes[0].tags[0].name, "layer");
  EXPECT_EQ(doc.nodes[0].tags[0].value, "core");
  EXPECT_EQ(doc.nodes[0].tags[1].name, "abstract");
}

/// A shown tag is written after the member, «word» or «word value», two spaces before each, in the node's order; a
/// tag not shown is not written (REQ-01736-1).
// @verifies VER-01736-1
TEST_F(TestVocabulary, AShownTagIsWrittenAfterTheMemberAndAHiddenOneIsNot) {
  const Vocabulary words(doc);
  Member m;
  m.name = "of";
  m.type = "thing";
  m.multiplicity = "0..*";
  EXPECT_EQ(words.label(row("link", m, "", {{"abstract", ""}, {"derived", ""}, {"layer", "core"}})),
            "of -> thing [0..*]  «derived»  «layer core»");
  EXPECT_EQ(words.label(row("link", m, "", {{"abstract", ""}})), "of -> thing [0..*]");
}

/// A node's tag whose word is not declared, or a tag word declared two ways, is refused naming it (REQ-01736-1).
// @verifies VER-01736-1
TEST_F(TestVocabulary, AnUndeclaredTagOrOneDeclaredTwoWaysIsRefused) {
  Node n = node("u", "unit", "record");
  n.tags = {{"shiny", ""}};
  doc.nodes.push_back(n);
  try {
    Vocabulary{doc};
    FAIL() << "an undeclared tag";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find("'shiny'"), std::string::npos) << e.what();
    EXPECT_NE(std::string(e.what()).find("'u'"), std::string::npos) << e.what();
  }
  doc.nodes.clear();
  doc.tags.push_back({"derived", false});
  try {
    Vocabulary{doc};
    FAIL() << "a tag declared two ways";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find("'derived'"), std::string::npos) << e.what();
  }
}

/// A row is composed from its parts with the notation its kind declares (REQ-01737-1).
TEST_F(TestVocabulary, ARowIsComposedFromItsPartsWithItsKindsNotation) {
  const Vocabulary words(doc);
  Member call;
  call.name = "plainBadge";
  call.params = std::vector<std::string>{"letter", "abstractLetter"};
  call.type = "Notation";
  EXPECT_EQ(words.label(row("op", call)), "+ plainBadge(letter, abstractLetter) → Notation");
  Member ref;
  ref.name = "verifies";
  ref.type = "requirement | constraint";
  ref.multiplicity = "0..*";
  ref.detail = "traces";
  EXPECT_EQ(words.label(row("link", ref, "")), "verifies -> requirement | constraint [0..*] : traces");
}

/// A kind with no notation, or a word not declared, takes the core's (REQ-01737-1).
TEST_F(TestVocabulary, AKindWithoutNotationTakesTheCores) {
  const Vocabulary words(doc);
  Member m;
  m.name = "tests";
  m.type = "names";
  m.multiplicity = "*";
  m.defaultValue = "[]";
  m.detail = "kept";
  EXPECT_EQ(words.label(row("field", m, "-")), "- tests: names [*] = []  kept");
  m.params = std::vector<std::string>{"a"};
  m.detail.clear();
  EXPECT_EQ(words.label(row("record", m)), "+ tests(a): names [*] = []");
}

/// A group whose part is absent or empty is left out, the text around it too; parameters absent are not an empty list,
/// which writes its parentheses (REQ-01737-1).
TEST_F(TestVocabulary, AGroupWhosePartIsAbsentIsOmittedAndNoParametersIsNotAnEmptyList) {
  const Vocabulary words(doc);
  Member m;
  m.name = "lanes";
  EXPECT_EQ(words.label(row("field", m, "")), "lanes");
  m.params = std::vector<std::string>{};
  EXPECT_EQ(words.label(row("field", m, "")), "lanes()");
  EXPECT_EQ(words.label(row("op", m)), "+ lanes()");
  m.params.reset();
  EXPECT_EQ(words.label(row("op", m)), "+ lanes()");  // the parentheses are the notation's own text
  Member ref;
  ref.name = "of";
  EXPECT_EQ(words.label(row("link", ref, "")), "of ->  []");  // what is outside a group is always written
}

/// A row without parts, and any box, keeps the label its tool wrote (REQ-01737-1).
TEST_F(TestVocabulary, ARowWithoutPartsKeepsItsToolsLabel) {
  const Vocabulary words(doc);
  Node r = node("u::x", "row", "op");
  r.label = "x  ·  run";
  r.tags = {{"derived", ""}};
  EXPECT_EQ(words.label(r), "x  ·  run");
  Node u = node("u", "unit", "record");
  u.label = "Record · 3";
  EXPECT_EQ(words.label(u), "Record · 3");
}

/// A notation naming a part the core does not know, a group naming two or none, or a brace that closes no group is
/// refused naming it (REQ-01737-1).
TEST_F(TestVocabulary, ANotationNamingAnUnknownPartIsRefused) {
  for (const char* bad : {"{name}{ as colour}", "{name type}", "{ - }", "{name", "name}"}) {
    SceneDocument d;
    d.kinds = {{"op", Role::Member, "", bad}};
    try {
      Vocabulary{d};
      ADD_FAILURE() << bad;
    } catch (const std::invalid_argument& e) {
      EXPECT_NE(std::string(e.what()).find(bad), std::string::npos) << e.what();
    }
  }
}

}  // namespace
