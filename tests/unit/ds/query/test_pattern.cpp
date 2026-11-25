#include <gtest/gtest.h>

#include "ds/graph/Graph.hpp"
#include "ds/kind/KindTable.hpp"
#include "ds/query/Pattern.hpp"

namespace {

using ds::kind::KindId;

/// A pattern takes an identity, a prefix, a container of any domain at any depth, or a template without its arity.
TEST(TestPattern, APatternTakesIdentitiesPrefixesAndContainersOfAnyDomain) {
  ds::kind::KindTable kinds = ds::kind::KindTable::entities();
  ds::kind::KindTable relations = ds::kind::KindTable::relations();
  const KindId module = kinds.add(ds::kind::kindId(1, 0), "module", "container");
  const KindId stage = kinds.add(ds::kind::kindId(1, 1), "stage", "container");  // another domain's container: a process's stage
  const KindId cls = kinds.add(ds::kind::kindId(1, 2), "class", "classifier");
  ds::graph::Graph g(kinds, relations);
  g.declare({module, "p@m", "m", "p"});
  g.declare({stage, "flow::Intake", "Intake", "flow"});
  const auto& a = g.declare({cls, "p@m::A", "A", "p@m"});
  const auto& inner = g.declare({cls, "p@m::A::In", "In", "p@m::A"});
  const auto& box = g.declare({cls, "p@m::Box<1>", "Box", "p@m"});
  const auto& step = g.declare({cls, "flow::Intake::Screen", "Screen", "flow::Intake"});
  EXPECT_TRUE(ds::query::Pattern(g, "p@m::A").takes(a));
  EXPECT_FALSE(ds::query::Pattern(g, "p@m::A").takes(inner));
  EXPECT_TRUE(ds::query::Pattern(g, "p@m::*").takes(inner));
  EXPECT_TRUE(ds::query::Pattern(g, "p@m").takes(inner));       // a module: what it holds at any depth
  EXPECT_TRUE(ds::query::Pattern(g, "flow::Intake").takes(step));  // a stage is a container too
  EXPECT_FALSE(ds::query::Pattern(g, "p@m::A").takes(step));
  EXPECT_TRUE(ds::query::Pattern(g, "p@m::Box").takes(box));    // a template without its arity
}

}  // namespace
