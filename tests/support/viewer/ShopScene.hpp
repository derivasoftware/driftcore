#ifndef DRIFTCORE_TESTS_SUPPORT_VIEWER_SHOPSCENE_HPP
#define DRIFTCORE_TESTS_SUPPORT_VIEWER_SHOPSCENE_HPP

#include <string>
#include <vector>

#include "drift/core/scene/IIdentities.hpp"
#include "drift/core/scene/SceneDocument.hpp"

namespace drift {
namespace core {
namespace testing {

/// A tool of the tests' own, not ds (DS-1071): a behaviour is written subject#seq, and subject#seq/scenario for a
/// named path. The core knows no grammar of identities; this shows it needs none.
class HashIdentities : public drift::core::scene::IIdentities {
 public:
  std::string subject(const std::string& identity) const override {
    const auto at = identity.find("#seq");
    return at == std::string::npos ? "" : identity.substr(0, at);
  }
  std::string scenario(const std::string& identity) const override {
    const auto at = identity.find("#seq/");
    return at == std::string::npos ? "" : identity.substr(at + 5);
  }
};

/// A small shop laid out by hand, as a tool would hand it to the viewer: a package with a cart, its lines, money and a
/// payment interface; who owns whom, who calls whom along a checkout, into the card's charge, and its declined path;
/// one requirement and its verification; a walkthrough of two steps.
class ShopScene {
 public:
  static drift::core::scene::SceneDocument make() {
    using drift::core::layout::Box;
    using drift::core::scene::Node;
    drift::core::scene::SceneDocument d;
    d.categories = {{"class", "structure"}, {"interface", "structure"}, {"package", "structure"}};
    const auto unit = [&d](const std::string& id, const std::string& label, const std::string& stereotype, Box at,
                           const std::vector<std::pair<std::string, std::string>>& rows, const std::string& kind) {
      d.nodes.push_back(Node{id, kind, "shop", label, stereotype, "+", {}, at, false, {}});
      double y = at.y + 34;
      for (const auto& r : rows) {
        const std::string member = r.second.find('(') == std::string::npos ? "attribute" : "method";
        d.nodes.push_back(Node{id + "::" + r.first, "row", id, r.second, member, "+", {}, Box{at.x + 8, y, at.w - 16, 20}, false, {}});
        y += 22;
      }
    };
    d.nodes.push_back(Node{"shop", "package", "", "shop", "package", "+", {}, Box{0, 0, 960, 420}, false, {}});
    unit("shop::Cart", "Cart", "class", Box{40, 60, 260, 132}, {{"add", "add(line: Line)"}, {"total", "total() -> Money"}, {"checkout", "checkout(card: IPayment)"}, {"lines", "lines: Line[*]"}}, "unit");
    unit("shop::Line", "Line", "class", Box{360, 60, 220, 88}, {{"price", "price() -> Money"}, {"quantity", "quantity: int"}}, "unit");
    unit("shop::Money", "Money", "class", Box{660, 60, 260, 66}, {{"plus", "plus(other: Money) -> Money"}}, "unit");
    unit("shop::IPayment", "IPayment", "interface", Box{40, 280, 280, 66}, {{"charge", "charge(amount: Money) -> bool"}}, "unit");
    unit("shop::Card", "Card", "class", Box{360, 280, 280, 66}, {{"charge", "charge(amount: Money) -> bool"}}, "unit");
    d.nodes[1].requirements = {"REQ-1"};
    for (auto& n : d.nodes)  // each box says its language, one of another; a member row says none (DS-1264)
      if (n.kind != "row") n.language = n.id == "shop::Card" ? "python" : "cpp";
    d.world = Box{0, 0, 960, 420};
    d.leanWorld = d.world;
    d.links = {{"shop::Cart::lines", "shop::Line", "owns", 1, "*", {}},
               {"shop::Line", "shop::Money", "uses", 1, "", {}},
               {"shop::Card", "shop::IPayment", "realises", 1, "", {}},
               {"shop::Cart::checkout", "shop::IPayment::charge", "calls", 1, "", {"shop::Cart::checkout#seq", "shop::Cart::checkout#seq/declined"}},
               {"shop::Cart::total", "shop::Line::price", "calls", 1, "", {"shop::Cart::checkout#seq"}}};
    d.diagrams = {{"overview", "class", {"shop::Cart", "shop::Line", "shop::Money", "shop::IPayment", "shop::Card"}}};
    d.titles = {{"REQ-1", "The cart shall charge its total once"}};
    // the checkout's charge goes on into the card's own (behaviour 2); the declined path stops at the interface
    d.behaviours = {{"shop::Cart::checkout", "shop::Cart::checkout", "", {{"shop::Line::price", "price()", -1, "Money"}, {"shop::IPayment::charge", "charge(total)", 2, "true"}}},
                    {"shop::Cart::checkout / declined", "shop::Cart::checkout", "declined", {{"shop::IPayment::charge", "charge(total)", -1, "false"}}},
                    {"shop::Card::charge", "shop::Card::charge", "", {{"shop::Money::plus", "plus(fee)", -1, "Money"}}}};
    d.tours = {{0, "method"}, {1, "method"}};
    d.requirements = {{"REQ-1", "requirement", "The cart shall charge its total once", "draft", "A checkout charges the payment the cart's total, once.", "", "", {"shop::Cart::checkout"}, "", {}, {}}};
    d.verifications = {{"VER-1", "Checkout charges once", "draft", "test", {"TestCart.ChargesOnce"}, {"REQ-1"}}};
    d.walkthroughs = {{"tour", "The checkout", {{"The cart", "overview", "", {"shop::Cart"}, {"shop::Cart::checkout"}, "shop::Cart", "A cart holds lines and charges once."},
                                                {"Paying", "overview", "shop::Cart::checkout#seq", {}, {"shop::IPayment"}, "shop::IPayment", "It charges through the payment interface."}}}};
    return d;
  }
};

}  // namespace testing
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_TESTS_SUPPORT_VIEWER_SHOPSCENE_HPP
