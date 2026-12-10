#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/HandedVersions.hpp"
#include "drift/core/workspace/Root.hpp"

namespace {

using drift::core::workspace::HandedVersions;
using drift::core::workspace::Root;

/// The versions come back in the order handed, each with its roots as given (REQ-01404-1).
TEST(TestHandedVersions, KeepsTheVersionsInTheOrderHandedWithTheirRoots) {
  HandedVersions source;
  source.add("z", {Root::of("spec", {{"a.ds", "z"}})});
  source.add("a", {Root::of("spec", {{"a.ds", "a"}}), Root::of("lib", {})});
  EXPECT_EQ(source.versions(), (std::vector<std::string>{"z", "a"}));
  EXPECT_EQ(source.roots("a").size(), 2u);
  EXPECT_EQ(source.roots("z").front().files.front().bytes, "z");
}

/// A version with no name, no root, handed twice, or asked for and never handed is refused (REQ-01404-1).
TEST(TestHandedVersions, RefusesNoNameNoRootTwiceAndAVersionNeverHanded) {
  HandedVersions source;
  EXPECT_THROW(source.add("", {Root::of("spec", {})}), std::invalid_argument);
  EXPECT_THROW(source.add("a", {}), std::invalid_argument);
  source.add("a", {Root::of("spec", {})});
  EXPECT_THROW(source.add("a", {Root::of("spec", {})}), std::invalid_argument);
  EXPECT_THROW(source.roots("b"), std::invalid_argument);
}

}  // namespace
