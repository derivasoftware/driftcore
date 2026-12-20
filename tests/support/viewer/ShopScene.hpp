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

/// A small shop measured, as a tool would hand it to the viewer, the core placing it (DS-1348): a package with a cart,
/// its lines, money and a payment interface; who owns whom, who calls whom along a checkout, into the card's charge,
/// and its declined path; one requirement and its verification; a walkthrough of two steps.
class ShopScene {
 public:
  static drift::core::scene::SceneDocument make() {
    using drift::core::scene::Node;
    drift::core::scene::SceneDocument d;
    d.categories = {{"class", "structure"}, {"interface", "structure"}, {"package", "structure"}};
    // a box's measures by its words, as a tool that knows its font would give them
    const auto node = [](const std::string& id, const std::string& kind, const std::string& parent, const std::string& label,
                         const std::string& stereotype) {
      Node n;
      n.id = id;
      n.kind = kind;
      n.parent = parent;
      n.label = label;
      n.stereotype = stereotype;
      n.visibility = "+";
      return n;
    };
    const auto unit = [&d, &node](const std::string& id, const std::string& label, const std::string& stereotype,
                                  const std::vector<std::pair<std::string, std::string>>& rows) {
      Node u = node(id, "unit", "shop", label, stereotype);
      u.measures.head = 60 + 8.0 * static_cast<double>(label.size());
      d.nodes.push_back(u);
      for (const auto& r : rows) {
        const std::string member = r.second.find('(') == std::string::npos ? "attribute" : "method";
        Node row = node(id + "::" + r.first, "row", id, r.second, member);
        row.measures.text = 16 + 7.0 * static_cast<double>(r.second.size());
        row.measures.name = 16 + 7.0 * static_cast<double>(r.first.size());
        d.nodes.push_back(row);
      }
    };
    Node shop = node("shop", "package", "", "shop", "package");
    shop.measures.head = 80;
    d.nodes.push_back(shop);
    unit("shop::Cart", "Cart", "class", {{"add", "add(line: Line)"}, {"total", "total() -> Money"}, {"checkout", "checkout(card: IPayment)"}, {"lines", "lines: Line[*]"}});
    unit("shop::Line", "Line", "class", {{"price", "price() -> Money"}, {"quantity", "quantity: int"}});
    unit("shop::Money", "Money", "class", {{"plus", "plus(other: Money) -> Money"}});
    unit("shop::IPayment", "IPayment", "interface", {{"charge", "charge(amount: Money) -> bool"}});
    unit("shop::Card", "Card", "class", {{"charge", "charge(amount: Money) -> bool"}});
    d.nodes[1].requirements = {"REQ-1"};
    for (auto& n : d.nodes)  // each box says its language, one of another; a member row says none (DS-1264)
      if (n.kind != "row") n.language = n.id == "shop::Card" ? "python" : "cpp";
    d.placement.unit = {34, 22, 20, 8, 10, 180, 300, 0, 0};
    d.placement.package = {40, 60, 40, 40, 60, 1.6, 0, 0, 0, 0};
    d.placement.root = {0, 0, 0, 0, 80, 1.6, 0};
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
