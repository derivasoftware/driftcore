// Offset: a place in a Region, four bytes of plain data (DS-708).
#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>

#include "drift/core/memory/Offset.hpp"

using drift::core::memory::Offset;

TEST(TestOffset, ADefaultOffsetNamesNoPlace) {
  const Offset<std::uint32_t> none;
  EXPECT_FALSE(none.valid());
  EXPECT_EQ(none.bytes, Offset<std::uint32_t>::noPlace());
}

TEST(TestOffset, AnOffsetIsPlainDataOfFourBytesComparedByItsPlace) {
  static_assert(std::is_trivially_copyable<Offset<double>>::value, "an Offset is plain data");
  EXPECT_EQ(sizeof(Offset<double>), 4u);
  EXPECT_TRUE((Offset<int>{8} == Offset<int>{8}));
  EXPECT_TRUE((Offset<int>{8} != Offset<int>{12}));
  EXPECT_TRUE(Offset<int>{0}.valid());
}
