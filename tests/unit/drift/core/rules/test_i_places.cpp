#include <gtest/gtest.h>

#include "drift/core/rules/IPlaces.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// An entity is placed where the tool read it, with its end.
TEST(TestIPlaces, AnEntityIsPlacedWhereTheToolReadIt) {
  t::ShopPlaces places;
  places.read["shop::Cart"] = {"/work/shop.ds", 3, 5, 9, 2};
  const drift::core::rules::IPlaces& p = places;
  EXPECT_EQ(p.of("shop::Cart").file, "/work/shop.ds");
  EXPECT_EQ(p.of("shop::Cart").endLine, 9);
  EXPECT_TRUE(p.of("shop::Nothing").file.empty());
}

}  // namespace
