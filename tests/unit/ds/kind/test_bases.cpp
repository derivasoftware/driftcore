#include <gtest/gtest.h>

#include <type_traits>
#include <unordered_set>

#include "ds/kind/Bases.hpp"
#include "ds/kind/Id.hpp"

namespace {

/// A domain written in C++ inherits the bases as types, one parent each, and every entity carries its Id.
struct Class : ds::kind::Classifier {
  bool abstract = false;
};

TEST(TestBases, ADomainsTypeInheritsTheBasesAndItsId) {
  static_assert(std::is_base_of<ds::kind::Classifier, Class>::value, "a class is-a classifier");
  static_assert(std::is_base_of<ds::kind::Entity, Class>::value, "and an entity");
  static_assert(!std::is_base_of<ds::kind::Artefact, Class>::value, "and no artefact");
  Class c;
  c.id = ds::kind::Id("shop::Cart");
  EXPECT_EQ(c.id.value, "shop::Cart");
  EXPECT_EQ(c.id, ds::kind::Id("shop::Cart"));
  std::unordered_set<ds::kind::Id> seen{c.id};
  EXPECT_EQ(seen.count(ds::kind::Id("shop::Cart")), 1u);
  ds::kind::Artefact a;
  a.status = "APPROVED";
  EXPECT_TRUE(a.id.empty());
}

}  // namespace
