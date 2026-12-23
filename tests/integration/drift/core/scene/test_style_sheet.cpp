// @verifies VER-01741-1
#include <gtest/gtest.h>

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/scene/StyleSheet.hpp"
#include "drift/core/viewer/ViewerPalette.hpp"

namespace {

using drift::core::scene::StyleLayer;
using drift::core::scene::StyleRule;
using drift::core::scene::StyleSheet;
using drift::core::scene::StyleSource;

/// The presentation layer's one language (DS-1336): sheets written as a design's style block, a tool's layer or the
/// reader's would write them, with identities of both drift tools; the core knows none of their words.
StyleSheet read(const std::string& text, StyleLayer layer = StyleLayer::Design, const std::string& file = "style.ds", int line = 3) {
  return StyleSheet({{layer, file, line, text}});
}

std::vector<std::string> values(const StyleRule& r, std::size_t clause) { return r.clauses.at(clause).values; }

/// A rule is its selector's clauses and its properties in the order written, with its layer, its source, its file and
/// the file's line (REQ-01741-1).
TEST(TestStyleSheet, ARuleIsASelectorAndItsPropertiesWithItsOrigin) {
  const StyleSheet sheet({{StyleLayer::Tool, "", 1, "kind class: letter C, accent hue-1\n"},
                          {StyleLayer::Design, "design/style.ds", 10, "// the design's own\n\nrole contract: italic, dim no\nlink owns: draw arrow"}});
  ASSERT_TRUE(sheet.problems().empty());
  ASSERT_EQ(sheet.rules().size(), 3u);
  const StyleRule& tool = sheet.rules()[0];
  EXPECT_EQ(tool.layer, StyleLayer::Tool);
  EXPECT_FALSE(tool.link);
  ASSERT_EQ(tool.clauses.size(), 1u);
  EXPECT_EQ(tool.clauses[0].key, "kind");
  EXPECT_EQ(values(tool, 0), std::vector<std::string>{"class"});
  EXPECT_EQ(tool.properties, (std::vector<std::pair<std::string, std::string>>{{"letter", "C"}, {"accent", "hue-1"}}));
  const StyleRule& design = sheet.rules()[1];
  EXPECT_EQ(design.layer, StyleLayer::Design);
  EXPECT_EQ(design.source, 1);
  EXPECT_EQ(design.file, "design/style.ds");
  EXPECT_EQ(design.line, 12);  // the third line of a text that starts on line 10
  EXPECT_EQ(design.selector, "role contract");
  EXPECT_EQ(design.properties, (std::vector<std::pair<std::string, std::string>>{{"italic", "yes"}, {"dim", "no"}}));
  const StyleRule& link = sheet.rules()[2];
  EXPECT_TRUE(link.link);
  ASSERT_EQ(link.clauses.size(), 1u);
  EXPECT_EQ(link.clauses[0].key, "kind");  // link owns: a relation's kind
  EXPECT_EQ(values(link, 0), std::vector<std::string>{"owns"});
}

/// The selector ends at the first colon followed by a space or the end of the line, so the identities of ds and dd
/// are read whole (REQ-01741-1).
TEST(TestStyleSheet, TheSelectorEndsAtAColonFollowedBySpaceSoIdentitiesAreReadWhole) {
  const StyleSheet sheet = read(
      "id driftcore@drift@core::scene::Placer: bold\n"
      "id driftspec:artefacts.requirement#attr:parent: dim\n"
      "in driftspec:views: dim\n"
      "id \"a: b\": italic");
  ASSERT_TRUE(sheet.problems().empty()) << sheet.problems()[0].message;
  ASSERT_EQ(sheet.rules().size(), 4u);
  EXPECT_EQ(values(sheet.rules()[0], 0), std::vector<std::string>{"driftcore@drift@core::scene::Placer"});
  EXPECT_EQ(values(sheet.rules()[1], 0), std::vector<std::string>{"driftspec:artefacts.requirement#attr:parent"});
  EXPECT_EQ(values(sheet.rules()[2], 0), std::vector<std::string>{"driftspec:views"});
  EXPECT_EQ(values(sheet.rules()[3], 0), std::vector<std::string>{"a: b"});
}

/// A tag is written as its word, for any value, or word=value for one; any value takes alternatives joined by a bar
/// (REQ-01741-1).
TEST(TestStyleSheet, ATagMatchesAnyValueOrTheOneGivenAndAlternativesAreJoinedByABar) {
  const StyleSheet sheet = read("tag layer: dim\ntag layer=core: bold\nkind class|dataclass: italic");
  ASSERT_TRUE(sheet.problems().empty());
  EXPECT_EQ(values(sheet.rules()[0], 0), std::vector<std::string>{"layer"});
  EXPECT_EQ(values(sheet.rules()[1], 0), std::vector<std::string>{"layer=core"});
  EXPECT_EQ(values(sheet.rules()[2], 0), (std::vector<std::string>{"class", "dataclass"}));
}

/// A selector's specificity is the sum of its keys' weights; * weighs nothing (REQ-01741-1).
TEST(TestStyleSheet, SpecificityIsTheSumOfItsKeys) {
  const StyleSheet sheet = read(
      "*: dim\nrole type: dim\nnode unit: dim\nkind class: dim\ntag abstract: dim\nvisibility -: dim\nin m: dim\nid m::A: dim\n"
      "in m role type kind class: dim\nlink: draw arrow\nlink from m to n: draw arrow");
  ASSERT_TRUE(sheet.problems().empty());
  std::vector<int> got;
  for (const StyleRule& r : sheet.rules()) got.push_back(r.specificity);
  EXPECT_EQ(got, (std::vector<int>{0, 1, 1, 2, 2, 2, 3, 5, 6, 0, 6}));
}

/// A line that ends in a comma goes on in the next, its origin the first line; a quoted value keeps its spaces and
/// commas (REQ-01741-1).
TEST(TestStyleSheet, ALineEndingInACommaGoesOnAndAQuotedValueKeepsItsSpaces) {
  const StyleSheet sheet = read("role type: fill #2a2620,\n  stroke #6b5a3a,\n  italic\nlink: dash \"5 4\"\nlink uses: dash 2 4");
  ASSERT_TRUE(sheet.problems().empty()) << sheet.problems()[0].message;
  ASSERT_EQ(sheet.rules().size(), 3u);
  EXPECT_EQ(sheet.rules()[0].line, 3);
  EXPECT_EQ(sheet.rules()[0].properties,
            (std::vector<std::pair<std::string, std::string>>{{"fill", "#2a2620"}, {"stroke", "#6b5a3a"}, {"italic", "yes"}}));
  EXPECT_EQ(sheet.rules()[1].properties, (std::vector<std::pair<std::string, std::string>>{{"dash", "5 4"}}));
  EXPECT_EQ(sheet.rules()[2].properties, (std::vector<std::pair<std::string, std::string>>{{"dash", "2 4"}}));
  EXPECT_EQ(sheet.rules()[1].line, 6);
}

/// A rule the sheet cannot read is left out as a problem naming its file and its line; the rules around it are kept
/// (REQ-01741-1).
TEST(TestStyleSheet, ABrokenRuleIsLeftOutAsAProblemNamingItsFileAndLine) {
  const StyleSheet sheet = read(
      "role type: dim\n"
      "role type dim\n"            // no separator
      "colour class: dim\n"        // no such key
      "kind: dim\n"                // a key without its value
      "role thing: dim\n"          // a role the core does not define
      "role type: glow yes\n"      // no such property
      "role type: layout fancy\n"  // a value the property does not take
      "role type: fill red!\n"     // not a colour
      "link: italic\n"             // a node's property on a relation
      "role type:\n"               // no property
      "kind class: bold",
      StyleLayer::Design, "domains/style.dd", 1);
  ASSERT_EQ(sheet.rules().size(), 2u);
  EXPECT_EQ(sheet.rules()[0].line, 1);
  EXPECT_EQ(sheet.rules()[1].line, 11);
  ASSERT_EQ(sheet.problems().size(), 9u);
  std::vector<int> lines;
  for (const auto& p : sheet.problems()) {
    EXPECT_EQ(p.file, "domains/style.dd");
    EXPECT_FALSE(p.message.empty());
    lines.push_back(p.line);
  }
  EXPECT_EQ(lines, (std::vector<int>{2, 3, 4, 5, 6, 7, 8, 9, 10}));
  EXPECT_NE(sheet.problems()[1].message.find("colour"), std::string::npos);
  EXPECT_NE(sheet.problems()[5].message.find("fancy"), std::string::npos);
}

/// A colour is #rrggbb or a token of the viewer's palette (DS-1354): a word the palette does not hold, hue-99, or a
/// colour of three digits, #abc, is a broken rule, left out as a problem naming its file and line, and changes no look;
/// a token it holds and #rrggbb read as before.
TEST(TestStyleSheet, AColourIsSixDigitsOrATokenTheViewersPaletteHolds) {
  const StyleSheet sheet = read(
      "kind class: accent hue-7, fill panel, stroke #1a2b3c\n"
      "kind class: accent hue-99\n"  // no such token
      "kind enum: fill nonesuch\n"    // no such token
      "link refs: color r-uses\n"
      "link owns: color purple\n"     // a colour's name is no token either
      "kind trait: accent #abc",      // three digits are no colour
      StyleLayer::Design, "design/style.ds", 7);
  ASSERT_EQ(sheet.rules().size(), 2u);
  EXPECT_EQ(sheet.rules()[0].line, 7);
  EXPECT_EQ(sheet.rules()[0].properties.at(0).second, "hue-7");
  EXPECT_EQ(sheet.rules()[1].line, 10);
  ASSERT_EQ(sheet.problems().size(), 4u);
  std::vector<int> lines;
  for (const auto& p : sheet.problems()) {
    EXPECT_EQ(p.file, "design/style.ds");
    lines.push_back(p.line);
  }
  EXPECT_EQ(lines, (std::vector<int>{8, 9, 11, 12}));
  EXPECT_NE(sheet.problems()[0].message.find("hue-99"), std::string::npos) << sheet.problems()[0].message;
  EXPECT_NE(sheet.problems()[0].message.find("palette"), std::string::npos) << sheet.problems()[0].message;
  EXPECT_NE(sheet.problems()[3].message.find("#rrggbb"), std::string::npos) << sheet.problems()[3].message;
}

/// The tokens a colour may name are the viewer page's, as the palette writes them (DS-1354): every one it holds, and
/// no other, so a token added to or taken from the page is one the sheet reads or refuses.
TEST(TestStyleSheet, TheTokensAColourNamesAreTheViewerPagesTokens) {
  std::set<std::string> page;
  const auto pages = drift::core::viewer::ViewerPalette::pages();
  for (const auto& token : pages.at("viewer")) page.insert(token.name);
  for (const std::string& t : page) EXPECT_TRUE(StyleSheet::tokens().count(t)) << "the sheet does not read " << t;
  for (const std::string& t : StyleSheet::tokens()) EXPECT_TRUE(page.count(t)) << "the page holds no " << t;
}

/// A tool's layer names the kinds and tags its tool declares, the core's roles, node kinds and relation kinds; a rule
/// naming another word is left out as a problem of its sheet, where it is written (REQ-01747-1).
/// A node takes its form, its corners and its header's badge, and a relation its badge, a word, and its draw as a badge;
/// a value outside the list is a problem (REQ-01756-1).
// @verifies VER-01756-1
TEST(TestStyleSheet, ANodeTakesItsFormCornersAndBadgeAndARelationItsBadge) {
  const StyleSheet sheet = read(
      "node interface: draw port, shape square, badge none\nnode package: draw frame, shape pill, badge letter\n"
      "link inherits: badge \u25c1\nlink uses: draw badge, badge none\nnode unit: draw circle\nnode unit: shape oval\n"
      "node unit: badge chip\nlink calls: draw port");
  ASSERT_EQ(sheet.rules().size(), 4u);
  using P = std::vector<std::pair<std::string, std::string>>;
  EXPECT_EQ(sheet.rules()[0].properties, (P{{"draw", "port"}, {"shape", "square"}, {"badge", "none"}}));
  EXPECT_EQ(sheet.rules()[1].properties, (P{{"draw", "frame"}, {"shape", "pill"}, {"badge", "letter"}}));
  EXPECT_EQ(sheet.rules()[2].properties, (P{{"badge", "\u25c1"}}));
  EXPECT_EQ(sheet.rules()[3].properties, (P{{"draw", "badge"}, {"badge", "none"}}));
  ASSERT_EQ(sheet.problems().size(), 4u);  // a node's form, corners and badge, and a relation's draw, from their lists
  for (std::size_t i = 0; i < 4; ++i) EXPECT_EQ(sheet.problems()[i].line, static_cast<int>(7 + i));
}

/// A node takes its highlight, a colour, and its note, a short text that may hold spaces when quoted; an empty note or
/// a highlight that is no colour is a problem (REQ-01757-1).
// @verifies VER-01757-1
TEST(TestStyleSheet, ANodeTakesItsHighlightAndItsNote) {
  const StyleSheet sheet = read(
      "id shop.cart::Cart: highlight r-uses, note \"look here, first\"\nid shop.pay: highlight #ffd166, dim\n"
      "id shop.pay: note \"\"\nid shop.pay: highlight Red\nlink owns: highlight bad",
      StyleLayer::Agent, "", 1);
  ASSERT_EQ(sheet.rules().size(), 2u);
  using P = std::vector<std::pair<std::string, std::string>>;
  EXPECT_EQ(sheet.rules()[0].properties, (P{{"highlight", "r-uses"}, {"note", "look here, first"}}));
  EXPECT_EQ(sheet.rules()[0].layer, StyleLayer::Agent);
  EXPECT_EQ(sheet.rules()[1].properties, (P{{"highlight", "#ffd166"}, {"dim", "yes"}}));
  ASSERT_EQ(sheet.problems().size(), 3u);  // an empty note, a colour no token spells, a relation's highlight
  EXPECT_EQ(sheet.problems()[0].line, 3);
  EXPECT_EQ(sheet.problems()[1].line, 4);
  EXPECT_EQ(sheet.problems()[2].line, 5);
}

// @verifies VER-01747-1
TEST(TestStyleSheet, AToolsLayerNamingAWordItDoesNotDeclareIsAProblem) {
  const std::set<std::string> declared = {"class", "layer"};
  const StyleSheet sheet({{StyleLayer::Tool, "", 1, "kind class: letter C\nkind entity: letter E\ntag layer=core: dim\ntag ghost: dim\nrole type: chip TYP\nlink realises: dash 6 4"},
                          {StyleLayer::Design, "style.ds", 1, "kind entity: bold"}},
                         declared);
  ASSERT_EQ(sheet.problems().size(), 2u);
  EXPECT_EQ(sheet.problems()[0].line, 2);
  EXPECT_EQ(sheet.problems()[0].message, "the tool's layer names 'entity', a word its tool does not declare");
  EXPECT_EQ(sheet.problems()[1].line, 4);
  ASSERT_EQ(sheet.rules().size(), 5u);  // the design names what it likes: it matches or it does not
  EXPECT_EQ(sheet.rules()[4].layer, StyleLayer::Design);
}

}  // namespace
