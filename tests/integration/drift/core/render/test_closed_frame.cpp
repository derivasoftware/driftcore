// @verifies VER-01326-1
#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

// a closed ref over the two lanes on the right, between two messages, and one over a single lane inside an alt that
// holds nothing else (DS-1024): as a story names a stretch another tells, `ref over shop, bank : SEQ_PAY`
const char* const kClosed = R"J({"ir": 1, "title": "closed", "kind": "sequence",
  "nodes": [{"id": "user", "kind": "lifeline", "classifier": "actor", "label": "user"},
            {"id": "shop", "kind": "lifeline", "classifier": "participant", "label": "shop"},
            {"id": "bank", "kind": "lifeline", "classifier": "participant", "label": "bank"},
            {"id": "pay", "kind": "frame", "classifier": "ref", "label": "ref SEQ_PAY", "span": [1, 1], "over": ["shop", "bank"]},
            {"id": "alt", "kind": "frame", "classifier": "alt", "label": "alt refused", "span": [3, 3]},
            {"id": "undo", "kind": "frame", "classifier": "ref", "label": "ref SEQ_UNDO", "span": [3, 3], "over": ["shop"]}],
  "edges": [{"from": "user", "to": "shop", "kind": "message", "label": "buy()", "order": 0},
            {"from": "shop", "to": "user", "kind": "message", "label": "done", "order": 2, "dashed": true}]})J";

class TestClosedFrame : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{sketch::palette()};
  const drift::core::render::IrDocument doc_ = drift::core::render::IrDocument::parse(kClosed);

  std::string svg() const { return drift::core::render::Svg(theme_, sketch::notation()).render(doc_); }
  std::string text() const { return drift::core::render::Text(theme_, sketch::notation()).render(doc_, false, 0); }

  /// The x of each lifeline's line, in the order the SVG draws them.
  static std::vector<int> lanes(const std::string& svg) {
    std::vector<int> out;
    const std::regex line(R"re(<line class="pr-lifeline-line" x1="(-?\d+)")re");
    for (auto it = std::sregex_iterator(svg.begin(), svg.end(), line); it != std::sregex_iterator(); ++it) out.push_back(std::stoi((*it)[1]));
    return out;
  }
};

/// A closed frame is drawn over the lifelines it names, on a row of its own, its kind in its tab and its label centred
/// in its body (DS-1024, REQ-01326-1): from the leftmost of them to the rightmost, past no other, and a frame round it
/// holds it.
TEST_F(TestClosedFrame, ItIsDrawnInSvgOverTheLanesItNamesWithItsLabelCentredInItsBody) {
  const std::string s = svg();
  const std::vector<int> x = lanes(s);
  ASSERT_EQ(x.size(), 3u) << s.substr(0, 600);
  const std::regex frame(R"re(<g class="pr-frame pr-frame-(\w+)" data-id="(\w+)" data-first="(\d+)" data-last="(\d+)" data-top="(\d+)" data-bottom="(\d+)"[^>]*><title>([^<]*)</title><rect x="(-?\d+)" y="0" width="(\d+)")re");
  struct Drawn {
    std::string kind, id, title;
    int top = 0, bottom = 0, left = 0, right = 0;
  };
  std::map<std::string, Drawn> f;
  for (auto it = std::sregex_iterator(s.begin(), s.end(), frame); it != std::sregex_iterator(); ++it) {
    const int left = std::stoi((*it)[8]);
    f[(*it)[2]] = {(*it)[1], (*it)[2], (*it)[7], std::stoi((*it)[5]), std::stoi((*it)[6]), left, left + std::stoi((*it)[9])};
  }
  ASSERT_EQ(f.size(), 3u) << s;
  const Drawn &pay = f["pay"], &alt = f["alt"], &undo = f["undo"];
  EXPECT_EQ(pay.title, "ref: SEQ_PAY");
  EXPECT_GT(pay.left, x[0]);  // past the user's lane, which it does not name
  EXPECT_LT(pay.left, x[1]);
  EXPECT_GT(pay.right, x[2]);
  EXPECT_LT(undo.left, x[1]);  // centred on the one lane it names, past neither other
  EXPECT_GT(undo.right, x[1]);
  EXPECT_GT(undo.left, x[0]);
  EXPECT_LT(undo.right, x[2]);
  EXPECT_LT(alt.left, undo.left);  // the alt round it holds it
  EXPECT_GT(alt.right, undo.right);
  EXPECT_LT(alt.top, undo.top);
  EXPECT_GT(alt.bottom, undo.bottom);
  EXPECT_LT(pay.bottom, alt.top);
  // over the lifelines, filled as a head is, after an empty row of its own the script moves it by
  const std::size_t drawnAt = s.find("<g class=\"pr-frame pr-frame-ref\" data-id=\"pay\"");
  EXPECT_LT(s.rfind("<line class=\"pr-lifeline-line\""), drawnAt);
  EXPECT_EQ(s.find("<g class=\"pr-frame pr-frame-ref\" data-id=\"pay\"", drawnAt + 1), std::string::npos);  // once
  EXPECT_NE(s.find("<g class=\"pr-row pr-ref-row\" data-row=\"1\""), std::string::npos);
  EXPECT_NE(s.find("style=\"fill:var(--pr-box-fill)\""), std::string::npos);
  // the label in the body, centred, under the tab's height
  const std::string centred = "<text class=\"pr-frame-cond\" x=\"" + std::to_string((pay.left + pay.right) / 2) + "\" y=\"";
  const std::size_t at = s.find(centred);
  ASSERT_NE(at, std::string::npos) << s;
  const std::size_t end = s.find('"', at + centred.size());
  EXPECT_GT(std::stoi(s.substr(at + centred.size(), end - at - centred.size())), 20);  // below the tab
  EXPECT_NE(s.find("text-anchor=\"middle\">SEQ_PAY</text>"), std::string::npos);
}

/// A terminal draws it as a box with its kind on its top and its label in its body, centred over the lanes it names
/// (DS-1024, REQ-01326-1).
TEST_F(TestClosedFrame, ItIsDrawnInTextWithItsKindOnItsTopAndItsLabelInItsBody) {
  const std::string t = text();
  std::vector<std::string> lines;
  std::istringstream in(t);
  for (std::string l; std::getline(in, l);) lines.push_back(l);
  std::size_t top = lines.size(), body = lines.size();
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (top == lines.size() && lines[i].find(" ref ") != std::string::npos) top = i;
    if (lines[i].find("SEQ_PAY") != std::string::npos) body = i;
  }
  ASSERT_LT(top, lines.size()) << t;
  ASSERT_LT(body, lines.size()) << t;
  EXPECT_GT(body, top);
  EXPECT_EQ(lines[top].find("SEQ_PAY"), std::string::npos) << t;  // the label is not on the top, only the kind
  EXPECT_NE(t.find("SEQ_UNDO"), std::string::npos) << t;
  // its body is blank: no lifeline runs through it, as none runs through a head
  const std::string& l = lines[body];
  const std::size_t open = l.find("\xE2\x94\x82"), close = l.rfind("\xE2\x94\x82");  // │
  ASSERT_LT(open, close) << t;
  EXPECT_EQ(l.substr(open, close - open).find("\xE2\x94\x86"), std::string::npos) << t;  // ┆
}

}  // namespace
