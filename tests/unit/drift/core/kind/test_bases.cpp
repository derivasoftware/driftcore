#include <gtest/gtest.h>

#include <type_traits>
#include <unordered_set>

#include "drift/core/kind/Bases.hpp"
#include "drift/core/kind/Id.hpp"

namespace {

/// A domain written in C++ inherits the bases as types, one parent each, and every entity carries its Id.
struct Class : drift::core::kind::Classifier {
  bool abstract = false;
};

TEST(TestBases, ADomainsTypeInheritsTheBasesAndItsId) {
  static_assert(std::is_base_of<drift::core::kind::Classifier, Class>::value, "a class is-a classifier");
  static_assert(std::is_base_of<drift::core::kind::Entity, Class>::value, "and an entity");
  static_assert(!std::is_base_of<drift::core::kind::Artefact, Class>::value, "and no artefact");
  Class c;
  c.id = drift::core::kind::Id("shop::Cart");
  EXPECT_EQ(c.id.value, "shop::Cart");
  EXPECT_EQ(c.id, drift::core::kind::Id("shop::Cart"));
  std::unordered_set<drift::core::kind::Id> seen{c.id};
  EXPECT_EQ(seen.count(drift::core::kind::Id("shop::Cart")), 1u);
  drift::core::kind::Artefact a;
  a.status = "APPROVED";
  EXPECT_TRUE(a.id.empty());
}

}  // namespace
