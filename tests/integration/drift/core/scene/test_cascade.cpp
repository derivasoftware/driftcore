// @verifies VER-01742-1
#include <gtest/gtest.h>

#include <map>
#include <string>
#include <vector>

#include "drift/core/scene/Cascade.hpp"
#include "drift/core/scene/SceneView.hpp"
#include "drift/core/viewer/Assets.hpp"

namespace {

using drift::core::scene::Cascade;
using drift::core::scene::Link;
using drift::core::scene::Looks;
using drift::core::scene::LookValue;
using drift::core::scene::Node;
using drift::core::scene::SceneDocument;
using drift::core::scene::StyleLayer;
using drift::core::scene::StyleSheet;
using drift::core::scene::StyleSource;

/// The looks a scene's rules resolve to (DS-1336): a scene of the tests' own, a package holding a module of two units
/// and an interface, their rows, and the relations between them; rules written in the layers a tool, a design, an
/// agent and a reader would write them in.
class TestCascade : public ::testing::Test {
 protected:
  SceneDocument doc;
  std::vector<std::string> roles;

  TestCascade() {
    add("p", "package", "", "package");
    add("p::m", "module", "p", "module");
    add("p::m::A", "unit", "p::m", "class");
    add("p::m::A#x", "row", "p::m::A", "attribute");
    add("p::m::A#y", "row", "p::m::A", "attribute", "-");
    add("p::m::B", "unit", "p::m", "record", "+", "value");
    add("p::m::B#z", "row", "p::m::B", "attribute");
    add("p::I", "interface", "p", "interface");
    doc.nodes[2].tags = {{"abstract", ""}, {"layer", "core"}};
    doc.nodes[5].tags = {{"layer", "tool"}};
    doc.links = {link("p::m::A", "p::I", "realises"), link("p::m::A#x", "p::m::B", "owns"), link("p::m::B", "p::m::A", "uses")};
  }

  void add(const std::string& id, const std::string& kind, const std::string& parent, const std::string& stereotype,
           const std::string& visibility = "+", const std::string& role = "") {
    Node n;
    n.id = id;
    n.kind = kind;
    n.parent = parent;
    n.stereotype = stereotype;
    n.visibility = visibility;
    doc.nodes.push_back(n);
    roles.push_back(role);
  }
  static Link link(const std::string& from, const std::string& to, const std::string& kind) {
    Link l;
    l.from = from;
    l.to = to;
    l.kind = kind;
    return l;
  }
  int at(const std::string& id) const {
    for (std::size_t i = 0; i < doc.nodes.size(); ++i)
      if (doc.nodes[i].id == id) return static_cast<int>(i);
    return -1;
  }

  struct Resolved {
    StyleSheet sheet;
    Looks looks;
    /// a node's property, "" when unset
    std::string node(int i, const std::string& p) const { return value(looks.sets[looks.nodes[i]], p).value; }
    std::string link(int j, const std::string& p) const { return value(looks.sets[looks.links[j]], p).value; }
    LookValue nodeValue(int i, const std::string& p) const { return value(looks.sets[looks.nodes[i]], p); }
    static LookValue value(const std::vector<LookValue>& set, const std::string& p) {
      for (const LookValue& v : set)
        if (v.property == p) return v;
      return {};
    }
  };

  Resolved resolve(const std::vector<StyleSource>& sources) const {
    Resolved r{StyleSheet(sources), {}};
    r.looks = Cascade(doc, r.sheet, roles).resolve();
    return r;
  }
};

/// A rule of a later layer wins over a rule of an earlier one, however much more specific that is (REQ-01742-1).
TEST_F(TestCascade, AHigherLayerWinsOverAMoreSpecificRuleBelow) {
  const auto r = resolve({{StyleLayer::Tool, "", 1, "id p::m::A: accent #111111\nkind interface: accent hue-2"},
                          {StyleLayer::Design, "style.ds", 1, "role type: accent #222222\nrole contract: accent #4f8f7a"}});
  EXPECT_EQ(r.node(at("p::m::A"), "accent"), "#222222");
  EXPECT_EQ(r.node(at("p::I"), "accent"), "#4f8f7a");
  EXPECT_EQ(r.sheet.rules()[r.nodeValue(at("p::m::A"), "accent").rule].layer, StyleLayer::Design);
}

/// Within a layer the more specific rule wins, and between rules as specific the later written (REQ-01742-1).
TEST_F(TestCascade, WithinALayerSpecificityThenOrderDecide) {
  const auto r = resolve({{StyleLayer::Design, "a.ds", 1, "id p::m::A: fill #aaaaaa\nrole type|value: fill #bbbbbb\nkind class: text #111111"},
                          {StyleLayer::Design, "b.ds", 1, "tag abstract: text #222222"}});
  EXPECT_EQ(r.node(at("p::m::A"), "fill"), "#aaaaaa");  // id, though written before
  EXPECT_EQ(r.node(at("p::m::B"), "fill"), "#bbbbbb");
  EXPECT_EQ(r.node(at("p::m::A"), "text"), "#222222");  // kind and tag weigh the same: the later source wins
}

/// text and dim come down from the parent when a node sets none, hidden reaches everything inside and nothing undoes
/// it; layout is not inherited (REQ-01742-1).
TEST_F(TestCascade, TextAndDimAreInheritedAndHiddenReachesWhatIsInside) {
  const auto r = resolve({{StyleLayer::Design, "style.ds", 1,
                           "id p::m: dim, text #999999, layout list\nid p::m::B: text #ffffff\nid p::m::A: hidden\nid p::m::A#x: hidden no"}});
  EXPECT_EQ(r.node(at("p::m::A#y"), "dim"), "yes");
  EXPECT_EQ(r.nodeValue(at("p::m::A#y"), "dim").inherited, at("p::m"));
  EXPECT_EQ(r.node(at("p::m::B#z"), "text"), "#ffffff");  // its parent's own, not the module's
  EXPECT_EQ(r.nodeValue(at("p::m::B#z"), "text").inherited, at("p::m::B"));
  EXPECT_EQ(r.node(at("p::m::A#x"), "hidden"), "yes");
  EXPECT_EQ(r.node(at("p::m::A"), "layout"), "");
  EXPECT_EQ(r.node(at("p::I"), "dim"), "");
}

/// A relation's rule picks by the relation's kind, its role (the core's, from its kind) and its ends, an end being
/// that node or inside it; a node's rule never holds for a relation (REQ-01742-1).
TEST_F(TestCascade, ARelationIsMatchedByKindRoleAndItsEnds) {
  const auto r = resolve({{StyleLayer::Core, "", 1, "link: draw touch\nlink role contract: draw arrow, dash 6 4"},
                          {StyleLayer::Design, "style.ds", 1, "link owns|uses: color #aa0000\nlink from p::m::A to p::m::B: width 2\n*: dim"}});
  EXPECT_EQ(r.link(0, "draw"), "arrow");
  EXPECT_EQ(r.link(0, "dash"), "6 4");
  EXPECT_EQ(r.link(1, "draw"), "touch");
  EXPECT_EQ(r.link(1, "color"), "#aa0000");
  EXPECT_EQ(r.link(2, "color"), "#aa0000");
  EXPECT_EQ(r.link(1, "width"), "2");  // from a row inside A to B
  EXPECT_EQ(r.link(2, "width"), "");   // the other way round
  EXPECT_EQ(r.link(0, "dim"), "");
}

/// Each property resolved keeps the rule that set it, and nodes that resolve alike share one look (REQ-01742-1).
TEST_F(TestCascade, EachPropertyKeepsTheRuleThatSetIt) {
  const auto r = resolve({{StyleLayer::Tool, "", 1, "kind attribute: text #777777"},
                          {StyleLayer::Design, "style.ds", 4, "visibility -: italic\nrole value: accent #333333"}});
  const LookValue italic = r.nodeValue(at("p::m::A#y"), "italic");
  ASSERT_GE(italic.rule, 0);
  EXPECT_EQ(r.sheet.rules()[italic.rule].selector, "visibility -");
  EXPECT_EQ(r.sheet.rules()[italic.rule].line, 4);
  EXPECT_EQ(r.node(at("p::m::B"), "accent"), "#333333");  // its own role, value
  EXPECT_EQ(r.looks.nodes[at("p::m::A#x")], r.looks.nodes[at("p::m::B#z")]);
  EXPECT_NE(r.looks.nodes[at("p::m::A#x")], r.looks.nodes[at("p::m::A#y")]);
  EXPECT_TRUE(r.looks.sets[0].empty());
  EXPECT_EQ(r.looks.nodes[at("p")], 0);
}

/// A rule that holds for no node and no relation is named, by its index, so its origin can be said (REQ-01742-1).
TEST_F(TestCascade, ARuleThatMatchesNothingIsNamedWithItsOrigin) {
  const auto r = resolve({{StyleLayer::Design, "style.dd", 5, "id p::m::Aa: bold\nrole type: bold\nlink calls: draw arrow\nin p::I: dim"}});
  ASSERT_EQ(r.looks.unmatched, (std::vector<int>{0, 2, 3}));
  EXPECT_EQ(r.sheet.rules()[0].file, "style.dd");
  EXPECT_EQ(r.sheet.rules()[0].line, 5);
}

/// The core's layer, compiled into the core, reads without a problem and names no word but the core's: its roles, its
/// node kinds, its relation kinds and their roles (REQ-01746-1).
// @verifies VER-01746-1
TEST_F(TestCascade, TheCoresLayerNamesOnlyRolesAndTheCoresKinds) {
  const StyleSheet core({{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()}});
  EXPECT_TRUE(core.problems().empty());
  ASSERT_FALSE(core.rules().empty());
  for (const auto& rule : core.rules())
    for (const auto& c : rule.clauses) {
      // a node's visibility is the core's too, its marks no tool's word: a private class's stroke (DS-1338); and an
      // artefact class of the traces panel, the core's word for it (DS-1355)
      EXPECT_TRUE(c.key == "role" || c.key == "node" || c.key == "visibility" || c.key == "artefact" ||
                  (rule.link && c.key == "kind"))
          << rule.selector;
      for (const std::string& v : c.values)
        EXPECT_TRUE(c.key == "visibility" ? (v == "+" || v == "-" || v == "#") : StyleSheet::coreWords().count(v) == 1u)
            << rule.selector << ": " << v;
    }
}

/// With the core's layer alone, a word no layer styles takes its role's look: a class is a type, a record a value
/// (REQ-01746-1).
// @verifies VER-01746-1
TEST_F(TestCascade, AKindNoLayerStylesTakesItsRolesLook) {
  const auto r = resolve({{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()}});
  EXPECT_EQ(r.node(at("p::m::A"), "letter"), "T");
  EXPECT_EQ(r.node(at("p::m::A"), "accent"), "role-type");
  EXPECT_EQ(r.node(at("p::m::B"), "letter"), "V");
  EXPECT_EQ(r.node(at("p::m::B"), "chip"), "VAL");
  EXPECT_EQ(r.node(at("p::I"), "letter"), "I");
  EXPECT_EQ(r.node(at("p"), "letter"), "P");
  EXPECT_EQ(r.looks.unmatched, std::vector<int>{});  // role function matches nothing here, and is no news
}

/// A tool's layer styles the kinds it declares above the core's, which still gives the rest their role's look
/// (REQ-01747-1).
// @verifies VER-01747-1
TEST_F(TestCascade, AToolsLayerStylesItsKindsAboveTheCores) {
  const auto r = resolve({{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()},
                          {StyleLayer::Tool, "", 1, "kind class: letter C, chip CLS, accent hue-1"}});
  EXPECT_EQ(r.node(at("p::m::A"), "letter"), "C");
  EXPECT_EQ(r.node(at("p::m::A"), "chip"), "CLS");
  EXPECT_EQ(r.node(at("p::m::A"), "accent"), "hue-1");
  EXPECT_EQ(r.sheet.rules()[r.nodeValue(at("p::m::A"), "letter").rule].layer, StyleLayer::Tool);
  EXPECT_EQ(r.node(at("p::m::B"), "letter"), "V");
}

/// The core's layer gives each node kind the form the viewer's one painter draws it in, its corners, fill and stroke; a
/// private class its stroke and dash; an interface its italic and no disc; a relation of inheritance its badge
/// (REQ-01756-1).
/// Each artefact class of the traces panel takes its look from the layers as a node does (REQ-01759-2): the classes
/// are those the declared panels name and the core gives none a look; a tool's domain does, a design's style above that and the agent's above all; a rule
/// with a key an artefact has not (in, id, role) holds for none, and a design's rule for one is no unmatched rule.
// @verifies VER-01759-2
TEST_F(TestCascade, EachArtefactClassTakesItsLookFromItsLayers) {
  const auto artefact = [](const Resolved& r, const std::string& kind, const std::string& p) {
    for (const auto& [k, set] : r.looks.artefacts)
      if (k == kind) return Resolved::value(r.looks.sets[set], p);
    return LookValue{};
  };
  const StyleSource core{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()};
  EXPECT_TRUE(resolve({core}).looks.artefacts.empty());  // a scene that declares no panel has no class
  drift::core::scene::SceneView view;
  view.panels = {{"demands", "demands", "req", drift::core::scene::ListOf::Artefacts, {"requirement", "constraint"}},
                 {"uses", "uses", "hue-2", drift::core::scene::ListOf::Contracts, {"usecase"}},
                 {"proofs", "proofs", "ok", drift::core::scene::ListOf::Proofs, {"verification"}},
                 {"checks", "checks", "bad", drift::core::scene::ListOf::Rules, {"diagnostic"}}};
  doc.view = view;
  const auto alone = resolve({core});
  ASSERT_EQ(alone.looks.artefacts.size(), 4u);
  EXPECT_EQ(alone.looks.artefacts[0].first, "constraint");  // in byte order, as the scene writes a record's fields
  EXPECT_EQ(alone.looks.artefacts[3].first, "verification");
  for (const char* p : {"letter", "chip", "accent"}) EXPECT_EQ(artefact(alone, "requirement", p).value, "") << p;
  const auto r = resolve({core,
                          {StyleLayer::Tool, "domains/x/requirement.dd", 12, "kind requirement: letter R, chip REQ, accent hue-7"},
                          {StyleLayer::Design, "design/style.ds", 1,
                           "kind requirement: accent #c0392b\nin p kind requirement: bold\nid REQ-1: italic\nkind usecase|verification: dim"},
                          {StyleLayer::Agent, "", 1, "artefact verification: accent bad"}});
  EXPECT_EQ(artefact(r, "requirement", "accent").value, "#c0392b");
  EXPECT_EQ(r.sheet.rules()[artefact(r, "requirement", "accent").rule].layer, StyleLayer::Design);
  EXPECT_EQ(artefact(r, "requirement", "letter").value, "R");
  EXPECT_EQ(r.sheet.rules()[artefact(r, "requirement", "letter").rule].layer, StyleLayer::Tool);
  EXPECT_EQ(artefact(r, "requirement", "bold").value, "");    // in p names a node: an artefact is none
  EXPECT_EQ(artefact(r, "requirement", "italic").value, "");  // nor an id: the look is the class's
  EXPECT_EQ(artefact(r, "usecase", "dim").value, "yes");
  EXPECT_EQ(artefact(r, "verification", "dim").value, "yes");
  EXPECT_EQ(artefact(r, "verification", "accent").value, "bad");  // the agent's layer wins
  EXPECT_EQ(artefact(r, "constraint", "accent").value, "");       // no layer names it
  // the design's rules for artefacts are used; those for nodes in p and REQ-1 match nothing here
  std::vector<std::string> unmatched;
  for (int u : r.looks.unmatched) unmatched.push_back(r.sheet.rules()[u].selector);
  EXPECT_EQ(unmatched, (std::vector<std::string>{"in p kind requirement", "id REQ-1"}));
}

// @verifies VER-01756-1
TEST_F(TestCascade, TheCoresLayerGivesEachNodeKindItsForm) {
  const auto r = resolve({{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()}});
  EXPECT_EQ(r.node(at("p"), "draw"), "frame");
  EXPECT_EQ(r.node(at("p"), "fill"), "pkg");
  EXPECT_EQ(r.node(at("p::m"), "draw"), "frame");
  EXPECT_EQ(r.node(at("p::m"), "fill"), "mod");
  EXPECT_EQ(r.node(at("p::m::A"), "draw"), "box");
  EXPECT_EQ(r.node(at("p::m::A"), "stroke"), "rule");
  EXPECT_EQ(r.node(at("p::I"), "draw"), "port");
  EXPECT_EQ(r.node(at("p::I"), "shape"), "square");
  EXPECT_EQ(r.node(at("p::I"), "italic"), "yes");
  EXPECT_EQ(r.node(at("p::I"), "badge"), "none");
  EXPECT_EQ(r.node(at("p::m::A#x"), "draw"), "");  // a row is drawn by its box
  EXPECT_EQ(r.link(0, "badge"), "\u25c1");      // A realises I
  EXPECT_EQ(r.link(1, "badge"), "");
  add("p::m::C", "unit", "p::m", "class", "-");
  const auto priv = resolve({{StyleLayer::Core, "core.style", 1, drift::core::viewer::Assets::coreStyle()}});
  EXPECT_EQ(priv.node(at("p::m::C"), "stroke"), "priv");
  EXPECT_EQ(priv.node(at("p::m::C"), "dash"), "5 3");
}

}  // namespace
