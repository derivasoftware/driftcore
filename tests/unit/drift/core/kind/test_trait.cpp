#include <gtest/gtest.h>

#include "drift/core/kind/Trait.hpp"

namespace {

using drift::core::kind::Trait;

/// A trait is a name and the fields a kind carrying it declares.
TEST(TestTrait, ATraitKeepsItsNameAndFields) {
  const Trait lifecycle{"lifecycle", {"status", "revision", "text"}};
  EXPECT_EQ(lifecycle.name, "lifecycle");
  EXPECT_EQ(lifecycle.fields, (std::vector<std::string>{"status", "revision", "text"}));
}

}  // namespace
