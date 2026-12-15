#include <gtest/gtest.h>

#include <string>

#include "drift/core/query/Naming.hpp"
#include "drift/core/query/Pattern.hpp"

namespace {

using drift::core::query::Naming;
using drift::core::query::Pattern;

const Naming kDriftSpec{"::", '<'};

/// One pattern, read once, taking an entity by its identity and scope (REQ-01663-1).
TEST(TestPattern, AnIdentityTakesItselfAndNothingItScopes) {
  const Pattern p("p@m::A", false, kDriftSpec);
  EXPECT_TRUE(p.takes("p@m::A", "p@m"));
  EXPECT_FALSE(p.takes("p@m::A::f", "p@m::A"));
  EXPECT_FALSE(p.prefix());
  EXPECT_FALSE(p.container());
}

TEST(TestPattern, APrefixTakesByIdentityOrByScope) {
  const Pattern p("p@m::*", false, kDriftSpec);
  EXPECT_TRUE(p.prefix());
  EXPECT_EQ(p.start(), "p@m::");
  EXPECT_EQ(p.whole(), "p@m");
  EXPECT_TRUE(p.takes("p@m::A", "p@m"));
  EXPECT_TRUE(p.takes("REQ-00001-1", "p@m"));  // an artefact written in the module: its scope, not its identity
  EXPECT_TRUE(p.takes("REQ-00002-1", "p@m::A"));
  EXPECT_FALSE(p.takes("p@m10::A", "p@m10"));  // p@m:: is no prefix of p@m10
  EXPECT_FALSE(p.takes("p@n::A", "p@n"));
  const Pattern bare("p@m*", false, kDriftSpec);  // a prefix with no separator before its *: no container of its own
  EXPECT_TRUE(bare.whole().empty());
  EXPECT_TRUE(bare.takes("p@m10::A", "p@m10"));
}

TEST(TestPattern, AContainerTakesWhatItHoldsAtAnyDepthAsTheToolSaysItIsOne) {
  const Pattern p("p@m", true, kDriftSpec);
  EXPECT_TRUE(p.container());
  EXPECT_EQ(p.start(), "p@m::");
  EXPECT_TRUE(p.takes("p@m", "p"));
  EXPECT_TRUE(p.takes("p@m::A", "p@m"));
  EXPECT_TRUE(p.takes("p@m::A::f", "p@m::A"));
  EXPECT_FALSE(p.takes("p@m1::A", "p@m1"));
  const Pattern notOne("p@m", false, kDriftSpec);  // the tool says it is no container: only itself
  EXPECT_FALSE(notOne.takes("p@m::A", "p@m"));
}

TEST(TestPattern, ATemplateWrittenWithoutItsArityTakesItsInstancesUnderTheToolsMark) {
  const Pattern p("p@m::List", false, kDriftSpec);
  EXPECT_TRUE(p.takes("p@m::List<T>", "p@m"));
  EXPECT_FALSE(p.takes("p@m::ListView<T>", "p@m"));
  const Pattern unmarked("p@m::List", false, Naming{"::", '\0'});  // a tool with no templates
  EXPECT_FALSE(unmarked.takes("p@m::List<T>", "p@m"));
}

TEST(TestPattern, TheSeparatorIsTheTools) {
  const Naming dotted{".", '['};
  const Pattern prefix("shop.cart.*", false, dotted);
  EXPECT_EQ(prefix.whole(), "shop.cart");
  EXPECT_TRUE(prefix.takes("REQ-7", "shop.cart"));
  EXPECT_TRUE(prefix.takes("shop.cart.Line", "shop.cart"));
  const Pattern container("shop", true, dotted);
  EXPECT_TRUE(container.takes("shop.cart.Line", "shop.cart"));
  EXPECT_FALSE(container.takes("shopping.Bag", "shopping"));
  EXPECT_TRUE(Pattern("shop.Map", false, dotted).takes("shop.Map[K]", "shop"));
}

}  // namespace
