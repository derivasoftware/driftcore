#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/kind/CoreBases.hpp"

namespace {

namespace k = drift::core::kind;

std::vector<std::string> names(const std::vector<k::Base>& bases) {
  std::vector<std::string> out;
  for (const auto& b : bases) out.push_back(b.name);
  return out;
}

/// The entity bases are METADOMAIN-2's, each a root: the three perspectives, then view and finding.
TEST(TestEntityBases, TheyAreThePerspectivesThenViewAndFindingEachARoot) {
  EXPECT_EQ(names(k::entityBases()), (std::vector<std::string>{"static", "dynamic", "logic", "view", "finding"}));
  for (const auto& b : k::entityBases()) EXPECT_TRUE(b.parent.empty()) << b.name;
  EXPECT_EQ(k::entityBases()[3].fields, (std::vector<std::string>{"include", "exclude", "depth"}));
}

/// The relation bases are the cross-perspective ones, each a root.
TEST(TestRelationBases, TheyAreTheCrossPerspectiveRelationsEachARoot) {
  EXPECT_EQ(names(k::relationBases()),
            (std::vector<std::string>{"of", "constrains", "traces", "shows", "about", "raised-by"}));
  for (const auto& b : k::relationBases()) EXPECT_TRUE(b.parent.empty()) << b.name;
}

/// The core's one trait is lifecycle, what was the artefact base.
TEST(TestCoreTraits, LifecycleCarriesStatusRevisionAndText) {
  ASSERT_EQ(k::coreTraits().size(), 1u);
  EXPECT_EQ(k::coreTraits()[0].name, "lifecycle");
  EXPECT_EQ(k::coreTraits()[0].fields, (std::vector<std::string>{"status", "revision", "text"}));
}

}  // namespace
