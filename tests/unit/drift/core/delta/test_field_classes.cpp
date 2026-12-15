#include <gtest/gtest.h>

#include "drift/core/delta/FieldClasses.hpp"

namespace {

using drift::core::delta::FieldClasses;
using drift::core::facts::FieldClass;

/// The named sets hold the classes they say, and with/without add and take one; content leaves out cosmetic and restated (REQ-01405-1, DS-1206).
TEST(TestFieldClasses, TheNamedSetsHoldTheClassesTheySay) {
  for (FieldClass c : {FieldClass::Semantic, FieldClass::Prose, FieldClass::Cosmetic, FieldClass::Derived,
                       FieldClass::Restated}) {
    EXPECT_TRUE(FieldClasses::all().has(c));
    EXPECT_FALSE(FieldClasses().has(c));
    EXPECT_EQ(FieldClasses::content().has(c), c != FieldClass::Cosmetic && c != FieldClass::Restated);
    EXPECT_EQ(FieldClasses::cosmetic().has(c), c == FieldClass::Cosmetic);
    EXPECT_EQ(FieldClasses::semantic().has(c), c == FieldClass::Semantic);
  }
  EXPECT_EQ(FieldClasses::content().with(FieldClass::Cosmetic).with(FieldClass::Restated), FieldClasses::all());
  EXPECT_NE(FieldClasses::content(), FieldClasses::all());
}

}  // namespace
