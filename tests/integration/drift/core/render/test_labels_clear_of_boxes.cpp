// @verifies VER-00878-1
#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/text/Text.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

struct Box {
  int x, y, w, h;
};

bool overlaps(const Box& a, const Box& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

/// A nested class diagram where one line runs through a box on its way (DIA-19 of the 0.3 analysis): its label "mid 1"
/// was printed over that box's «enum» mark.
const std::string kNested =
      R"J({"ir":1,"title":"CL_Nested","kind":"class","nodes":[{"classifier":"package","id":"zoo@outer","kind":"container)J"
      R"J(","label":"outer"},{"classifier":"package","id":"zoo@outer@middle","kind":"container","label":"middle","parent)J"
      R"J(":"zoo@outer"},{"classifier":"package","id":"zoo@outer@middle@inner","kind":"container","label":"inner","paren)J"
      R"J(t":"zoo@outer@middle"},{"classifier":"namespace","id":"zoo@outer@middle@inner@deep","kind":"container","label")J"
      R"J(:"deep","parent":"zoo@outer@middle@inner"},{"classifier":"namespace","id":"zoo@outer@middle@mid","kind":"conta)J"
      R"J(iner","label":"mid","parent":"zoo@outer@middle"},{"classifier":"namespace","id":"zoo@outer@top","kind":"contai)J"
      R"J(ner","label":"top","parent":"zoo@outer"},{"abstract":false,"classifier":"class","id":"zoo@outer@middle@inner@d)J"
      R"J(eep::Deep","kind":"box","label":"Deep","parent":"zoo@outer@middle@inner@deep","sectionKinds":["attributes","me)J"
      R"J(thods"],"sections":[["- lion: zoo@base::Lion"],["+ dig(node: zoo@pairs::Node) -> void"]]},{"abstract":false,"c)J"
      R"J(lassifier":"class","id":"zoo@outer@middle@mid::Mid","kind":"box","label":"Mid","parent":"zoo@outer@middle@mid")J"
      R"J(,"sectionKinds":["attributes"],"sections":[["- deep: zoo@outer@middle@inner@deep::Deep"]]},{"classifier":"enum)J"
      R"J(","id":"zoo@outer@top::Colour","kind":"box","label":"Colour","parent":"zoo@outer@top","sectionKinds":["attribu)J"
      R"J(tes"],"sections":[["Red","Green","Blue"]],"stereotype":"enum"},{"abstract":false,"classifier":"dataclass","id")J"
      R"J(:"zoo@outer@top::Point","kind":"box","label":"Point","parent":"zoo@outer@top","sectionKinds":["attributes"],"s)J"
      R"J(ections":[["+ x: int","+ y: int","+ colour: Colour"]]},{"abstract":false,"classifier":"class","id":"zoo@outer@)J"
      R"J(top::Top","kind":"box","label":"Top","parent":"zoo@outer@top","sectionKinds":["attributes"],"sections":[["- mi)J"
      R"J(d: zoo@outer@middle@mid::Mid","- points: std::vector<Point>"]]},{"classifier":"function","id":"zoo@outer@top::)J"
      R"J(helper","kind":"box","label":"helper","parent":"zoo@outer@top","sectionKinds":["methods"],"sections":[["+ help)J"
      R"J(er(p: Point) -> Top"]],"stereotype":"function"}],"edges":[{"from":"zoo@outer@middle@mid::Mid","kind":"composit)J"
      R"J(ion","label":"deep 1","to":"zoo@outer@middle@inner@deep::Deep"},{"from":"zoo@outer@top::Point","kind":"associa)J"
      R"J(tion","label":"colour 1","to":"zoo@outer@top::Colour"},{"from":"zoo@outer@top::Top","kind":"aggregation","labe)J"
      R"J(l":"mid 1","to":"zoo@outer@middle@mid::Mid"},{"from":"zoo@outer@top::Top","kind":"composition","label":"points)J"
      R"J( *","to":"zoo@outer@top::Point"},{"from":"zoo@outer@top::helper","kind":"dependency","to":"zoo@outer@top::Poin)J"
      R"J(t"},{"from":"zoo@outer@top::helper","kind":"dependency","to":"zoo@outer@top::Top"}]})J";

/// No label of a straight-line edge covers a box (DS-868): each one is set beside its line where its text is clear.
TEST(TestLabelsClearOfBoxes, NoLabelOfALineCoversABox) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container)
      .shape("box", drift::core::render::Notation::Shape::box);
  const std::string svg = drift::core::render::Svg(theme, notation).render(drift::core::render::IrDocument::parse(kNested));
  std::vector<Box> boxes;
  const std::regex box(R"re(<rect x="(-?\d+)" y="(-?\d+)" width="(\d+)" height="(\d+)" rx="4"/>)re");
  for (auto m = std::sregex_iterator(svg.begin(), svg.end(), box); m != std::sregex_iterator(); ++m)
    boxes.push_back({std::stoi((*m)[1]), std::stoi((*m)[2]), std::stoi((*m)[3]), std::stoi((*m)[4])});
  ASSERT_EQ(boxes.size(), 6u);  // the six classes; the packages are frames, not boxes
  const std::regex label(R"re(<text class="pr-edge-label" x="(-?\d+)" y="(-?\d+)">([^<]*)</text>)re");
  int labels = 0;
  for (auto m = std::sregex_iterator(svg.begin(), svg.end(), label); m != std::sregex_iterator(); ++m, ++labels) {
    const std::string text = (*m)[3];
    const Box covers{std::stoi((*m)[1]), std::stoi((*m)[2]) - 11, static_cast<int>(text.size()) * 6, 13};
    for (const Box& b : boxes) EXPECT_FALSE(overlaps(covers, b)) << '"' << text << "\" covers a box at " << b.x << "," << b.y;
  }
  EXPECT_EQ(labels, 4);
}

/// The terminal sets each label by the same search (DS-868): it draws the boxes over the edges, so a label written under
/// a box would be lost; every label of the drawing is written whole.
TEST(TestLabelsClearOfBoxes, TheTerminalWritesEveryLabelWhole) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container)
      .shape("box", drift::core::render::Notation::Shape::box);
  const std::string drawn = drift::core::render::Text(theme, notation).render(drift::core::render::IrDocument::parse(kNested), false);
  for (const char* label : {"deep 1", "colour 1", "mid 1", "points *"}) EXPECT_NE(drawn.find(label), std::string::npos) << label << "\n" << drawn;
}

/// A calls diagram in one module (driftspec's corpus, CALLS_ini): drawn 40 columns wide, the label "passes as reader"
/// was set across the module's right border, wiping it out (DS-897).
const std::string kOneModule =
    R"J({"edges":[{"from":"inih@ini::ini_parse","kind":"call","to":"inih@ini::ini_parse_file"},{"from":"inih@ini::ini_)J"
    R"J(parse_file","kind":"call","to":"inih@ini::ini_parse_stream"},{"from":"inih@ini::ini_parse_stream","kind":"depe)J"
    R"J(ndency","label":"reader","to":"inih@ini::ini_reader"},{"from":"inih@ini::ini_parse_stream","kind":"call","to":)J"
    R"J("inih@ini::ini_lskip"},{"from":"inih@ini::ini_parse_stream","kind":"call","to":"inih@ini::ini_rstrip"},{"from")J"
    R"J(:"inih@ini::ini_parse_stream","kind":"dependency","label":"handler","to":"inih@ini::ini_handler"},{"from":"ini)J"
    R"J(h@ini::ini_parse_stream","kind":"call","to":"inih@ini::ini_find_chars_or_comment"},{"from":"inih@ini::ini_pars)J"
    R"J(e_stream","kind":"call","to":"inih@ini::ini_strncpy0"},{"from":"inih@ini::ini_parse_string","kind":"call","to")J"
    R"J(:"inih@ini::ini_parse_string_length"},{"from":"inih@ini::ini_parse_string_length","kind":"call","to":"inih@ini)J"
    R"J(::ini_parse_stream"},{"from":"inih@ini::ini_parse_string_length","kind":"dependency","label":"passes as reader)J"
    R"J(","to":"inih@ini::ini_reader_string"}],"ir":1,"kind":"calls","nodes":[{"classifier":"namespace","id":"inih@ini)J"
    R"J(","kind":"container","label":"ini"},{"classifier":"function","id":"inih@ini::ini_find_chars_or_comment","kind")J"
    R"J(:"box","label":"ini_find_chars_or_comment","parent":"inih@ini","stereotype":"private","title":"- ini_find_char)J"
    R"J(s_or_comment(s: const char*, chars: const char*) -> char*"},{"classifier":"class","id":"inih@ini::ini_handler")J"
    R"J(,"kind":"box","label":"ini_handler","parent":"inih@ini"},{"classifier":"function","id":"inih@ini::ini_lskip",")J"
    R"J(kind":"box","label":"ini_lskip","parent":"inih@ini","stereotype":"private","title":"- ini_lskip(s: const char*)J"
    R"J() -> char*"},{"classifier":"function","id":"inih@ini::ini_parse","kind":"box","label":"ini_parse","parent":"in)J"
    R"J(ih@ini","sectionKinds":["attributes"],"sections":[["calls fopen, fclose"]],"title":"+ ini_parse(filename: cons)J"
    R"J(t char*, handler: ini_handler, user: void*) -> int"},{"classifier":"function","id":"inih@ini::ini_parse_file",)J"
    R"J("kind":"box","label":"ini_parse_file","parent":"inih@ini","title":"+ ini_parse_file(file: FILE*, handler: ini_)J"
    R"J(handler, user: void*) -> int"},{"classifier":"function","id":"inih@ini::ini_parse_stream","kind":"box","label")J"
    R"J(:"ini_parse_stream","parent":"inih@ini","title":"+ ini_parse_stream(reader: ini_reader, stream: void*, handler)J"
    R"J(: ini_handler, user: void*) -> int"},{"classifier":"function","id":"inih@ini::ini_parse_string","kind":"box",")J"
    R"J(label":"ini_parse_string","parent":"inih@ini","title":"+ ini_parse_string(string: const char*, handler: ini_ha)J"
    R"J(ndler, user: void*) -> int"},{"classifier":"function","id":"inih@ini::ini_parse_string_length","kind":"box","l)J"
    R"J(abel":"ini_parse_string_length","parent":"inih@ini","title":"+ ini_parse_string_length(string: const char*, le)J"
    R"J(ngth: size_t, handler: ini_handler, user: void*) -> int"},{"classifier":"class","id":"inih@ini::ini_reader","k)J"
    R"J(ind":"box","label":"ini_reader","parent":"inih@ini"},{"classifier":"function","id":"inih@ini::ini_reader_strin)J"
    R"J(g","kind":"box","label":"ini_reader_string","parent":"inih@ini","stereotype":"private","title":"- ini_reader_s)J"
    R"J(tring(str: char*, num: int, stream: void*) -> char*"},{"classifier":"function","id":"inih@ini::ini_rstrip","ki)J"
    R"J(nd":"box","label":"ini_rstrip","parent":"inih@ini","stereotype":"private","title":"- ini_rstrip(s: char*, end:)J"
    R"J( char*) -> char*"},{"classifier":"function","id":"inih@ini::ini_strncpy0","kind":"box","label":"ini_strncpy0",)J"
    R"J("parent":"inih@ini","stereotype":"private","title":"- ini_strncpy0(dest: char*, src: const char*, size: size_t)J"
    R"J() -> char*"}],"title":"CALLS_ini"})J";

/// A container is no box, but a label is not set across its border either (DS-897): drawn 40 columns wide, the label of
/// a line in one module is written with the module's border on both sides of it.
TEST(TestLabelsClearOfBoxes, TheTerminalKeepsALabelWhollyInItsModuleAtANarrowWidth) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container)
      .shape("box", drift::core::render::Notation::Shape::box);
  const std::string drawn =
      drift::core::render::Text(theme, notation).render(drift::core::render::IrDocument::parse(kOneModule), false, 40);
  const std::size_t at = drawn.find("passes as reader");
  ASSERT_NE(at, std::string::npos) << drawn;
  const std::size_t from = drawn.rfind('\n', at) + 1, to = drawn.find('\n', at);
  const std::string row = drawn.substr(from, to - from);
  const std::string border = "\xE2\x94\x82";  // │
  EXPECT_NE(row.rfind(border, at - from), std::string::npos) << "the module's left border before it\n" << drawn;
  EXPECT_NE(row.find(border, at - from), std::string::npos) << "the module's right border after it\n" << drawn;
}

/// A state machine whose transitions carry long labels (DS-905, found by the blind tests of the skill): drawn in a
/// terminal, lines of later transitions ran through the labels written before them, so "paymentAuthorisationReceived"
/// read "paymentAuthorisationRecei│ed".
const std::string kLongTransitions =
    R"J({"edges":[{"from":"shop@orders::Order::state::initial","kind":"association","to":"shop@orders::Order::state::D)J"
    R"J(raft"},{"from":"shop@orders::Order::state::Cancelled","kind":"association","to":"shop@orders::Order::state::fi)J"
    R"J(nal::Cancelled"},{"from":"shop@orders::Order::state::Draft","kind":"association","label":"submitForPaymentAuth)J"
    R"J(orisation [the basket holds at least one item] / reserve","to":"shop@orders::Order::state::AwaitingPayment"},{)J"
    R"J("from":"shop@orders::Order::state::AwaitingPayment","kind":"association","label":"paymentAuthorisationReceived)J"
    R"J(","to":"shop@orders::Order::state::Paid"},{"from":"shop@orders::Order::state::AwaitingPayment","kind":"associa)J"
    R"J(tion","label":"cancelBeforeShipping","to":"shop@orders::Order::state::Cancelled"},{"from":"shop@orders::Order:)J"
    R"J(:state::Draft","kind":"association","label":"cancelBeforeShipping","to":"shop@orders::Order::state::Cancelled")J"
    R"J(}],"ir":1,"kind":"state","nodes":[{"classifier":"initial","id":"shop@orders::Order::state::initial","kind":"in)J"
    R"J(itial","label":"","title":"where Order starts"},{"classifier":"state","id":"shop@orders::Order::state::Draft",)J"
    R"J("kind":"state","label":"Draft"},{"classifier":"state","id":"shop@orders::Order::state::AwaitingPayment","kind")J"
    R"J(:"state","label":"AwaitingPayment"},{"classifier":"state","id":"shop@orders::Order::state::Paid","kind":"state)J"
    R"J(","label":"Paid"},{"classifier":"state","id":"shop@orders::Order::state::Cancelled","kind":"state","label":"Ca)J"
    R"J(ncelled"},{"classifier":"final","id":"shop@orders::Order::state::final::Cancelled","kind":"final","label":"",")J"
    R"J(title":"Order ends in Cancelled"}],"title":"ST_Order"})J";

/// Every label is written after every line (DS-905): no other edge's line runs through it, so each is written whole.
TEST(TestLabelsClearOfBoxes, NoLineRunsThroughALabelInTheTerminal) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::string drawn = drift::core::render::Text(theme, sketch::notation())
                                .render(drift::core::render::IrDocument::parse(kLongTransitions), false);
  for (const char* label : {"submitForPaymentAuthorisation [the basket holds at least one item] / reserve",
                            "paymentAuthorisationReceived", "cancelBeforeShipping"})
    EXPECT_NE(drawn.find(label), std::string::npos) << label << "\n" << drawn;
}

/// Given a width, a terminal drawing that its labels would make wider wraps them (DS-908): every row keeps within the
/// width and every word of every label is still written. Under a width it already keeps, no label is wrapped.
// @verifies VER-00849-1
TEST(TestLabelsClearOfBoxes, TheTerminalWrapsALongLabelToKeepWithinTheWidth) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::size_t width = 60;
  const std::string drawn = drift::core::render::Text(theme, sketch::notation())
                                .render(drift::core::render::IrDocument::parse(kLongTransitions), false, width);
  std::size_t from = 0;
  while (from < drawn.size()) {
    const std::size_t to = std::min(drawn.find('\n', from), drawn.size());
    const std::string row = drawn.substr(from, to - from);
    EXPECT_LE(drift::core::text::characters(row), width) << row << "\n" << drawn;
    from = to + 1;
  }
  for (const char* word : {"submitForPaymentAuthorisation", "[the", "basket", "holds", "at", "least", "one", "item]",
                           "reserve", "paymentAuthorisationReceived", "cancelBeforeShipping"})
    EXPECT_NE(drawn.find(word), std::string::npos) << word << "\n" << drawn;
  const std::string wide = drift::core::render::Text(theme, sketch::notation())
                               .render(drift::core::render::IrDocument::parse(kLongTransitions), false, 100);
  EXPECT_NE(wide.find("submitForPaymentAuthorisation [the basket holds at least one item] / reserve"), std::string::npos)
      << wide;
}

/// A state machine whose loop carries a long guard and action (DS-909): under -w 40 its label was written whole beyond
/// the loop, 97 columns wide.
const std::string kLongLoop =
    R"J({"edges":[{"from":"shop@orders::Order::state::initial","kind":"association","to":"shop@orders::Order::state::O)J"
    R"J(pen"},{"from":"shop@orders::Order::state::Paid","kind":"association","to":"shop@orders::Order::state::final::P)J"
    R"J(aid"},{"from":"shop@orders::Order::state::Open","kind":"association","label":"addItem [the item is in stock an)J"
    R"J(d the basket is not full] / recalculate","to":"shop@orders::Order::state::Open"},{"from":"shop@orders::Order::)J"
    R"J(state::Open","kind":"association","label":"pay","to":"shop@orders::Order::state::Paid"}],"ir":1,"kind":"state")J"
    R"J(,"nodes":[{"classifier":"initial","id":"shop@orders::Order::state::initial","kind":"initial","label":"","title)J"
    R"J(":"where Order starts"},{"classifier":"state","id":"shop@orders::Order::state::Open","kind":"state","label":"O)J"
    R"J(pen"},{"classifier":"state","id":"shop@orders::Order::state::Paid","kind":"state","label":"Paid"},{"classifier)J"
    R"J(":"final","id":"shop@orders::Order::state::final::Paid","kind":"final","label":"","title":"Order ends in Paid")J"
    R"J(}],"title":"ST_Loop"})J";

/// Given a width, a loop's label wraps as any other does (DS-909): every row keeps within the width, every word written.
// @verifies VER-00849-1
TEST(TestLabelsClearOfBoxes, TheTerminalWrapsALoopsLongLabelToKeepWithinTheWidth) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::size_t width = 40;
  const std::string drawn =
      drift::core::render::Text(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(kLongLoop), false, width);
  std::size_t from = 0;
  while (from < drawn.size()) {
    const std::size_t to = std::min(drawn.find('\n', from), drawn.size());
    const std::string row = drawn.substr(from, to - from);
    EXPECT_LE(drift::core::text::characters(row), width) << row << "\n" << drawn;
    from = to + 1;
  }
  for (const char* word : {"addItem", "[the", "item", "is", "in", "stock", "and", "basket", "not", "full]", "recalculate"})
    EXPECT_NE(drawn.find(word), std::string::npos) << word << "\n" << drawn;
}

}  // namespace
