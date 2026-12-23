#include <gtest/gtest.h>

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/query/Naming.hpp"
#include "drift/core/query/Pattern.hpp"

namespace {

using drift::core::query::Naming;
using drift::core::query::Pattern;

/// An entity as a view selects it: its identity, the scope it is written in, and whether the tool holds it as a
/// container.
struct Written {
  std::string id;
  std::string scope;
  bool container = false;
};

/// What a view shows: every entity an include takes and no exclude takes, the patterns read once against what the
/// tool says of each name (REQ-01663-1).
std::vector<std::string> shown(const std::vector<Written>& model, const std::vector<std::string>& include,
                               const std::vector<std::string>& exclude, const Naming& naming) {
  const auto read = [&](const std::vector<std::string>& texts) {
    std::vector<Pattern> out;
    for (const std::string& text : texts) {
      bool container = false;
      for (const Written& w : model) container = container || (w.id == text && w.container);
      out.emplace_back(text, container, naming);
    }
    return out;
  };
  const std::vector<Pattern> in = read(include), out = read(exclude);
  std::vector<std::string> shown;
  for (const Written& w : model) {
    bool taken = false, dropped = false;
    for (const Pattern& p : in) taken = taken || p.takes(w.id, w.scope);
    for (const Pattern& p : out) dropped = dropped || p.takes(w.id, w.scope);
    if (taken && !dropped) shown.push_back(w.id);
  }
  return shown;
}

// @verifies VER-01663-1
TEST(TestPattern, AViewShowsWhatItsIncludesTakeLessWhatItsExcludesTakeWithTheToolsNamingAndContainers) {
  const std::vector<Written> model = {
      {"shop", "", true},
      {"shop@cart", "shop", true},
      {"shop@cart::Cart", "shop@cart"},
      {"shop@cart::Cart::add", "shop@cart::Cart"},
      {"shop@cart::List<T>", "shop@cart"},
      {"REQ-00001-1", "shop@cart"},
      {"shop@cart10", "shop", true},
      {"shop@cart10::Old", "shop@cart10"},
      {"shop@pay::Pay", "shop@pay"},
  };
  const Naming ds{"::", '<'};
  EXPECT_EQ(shown(model, {"shop@cart"}, {"shop@cart::List"}, ds),
            (std::vector<std::string>{"shop@cart", "shop@cart::Cart", "shop@cart::Cart::add", "REQ-00001-1"}));
  EXPECT_EQ(shown(model, {"shop@cart::*"}, {"REQ-00001-1"}, ds),
            (std::vector<std::string>{"shop@cart::Cart", "shop@cart::Cart::add", "shop@cart::List<T>"}));
  EXPECT_EQ(shown(model, {"shop@cart", "shop@cart10"}, {"shop@cart::Cart::*", "shop@cart1*"}, ds),
            (std::vector<std::string>{"shop@cart", "shop@cart::Cart", "shop@cart::List<T>", "REQ-00001-1"}));
}

}  // namespace
