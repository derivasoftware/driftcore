// The layout rule (CST-00015-2): every row type the memory module puts in a Region is plain data of fixed width, with
// no pointer. The compiler checks what it can through Region::holds; this list names every row type in use and checks
// the rest field by field, so a new row type is added here or the rule is not kept.
#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>

#include "drift/core/memory/Offset.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Strings.hpp"

using namespace drift::core::memory;

namespace {
template <class T>
constexpr bool fixedWidth() {
  return std::is_same<T, std::uint8_t>::value || std::is_same<T, std::uint16_t>::value ||
         std::is_same<T, std::uint32_t>::value || std::is_same<T, std::uint64_t>::value ||
         std::is_same<T, std::int8_t>::value || std::is_same<T, std::int32_t>::value ||
         std::is_same<T, std::int64_t>::value || std::is_same<T, char>::value;
}
}  // namespace

// @verifies VER-00422-2
TEST(TestLayoutRuns, EveryRowTypeInUseHoldsFixedWidthFieldsAndNoPointer) {
  // the rows of the module's own Columns: Strings' blob, offsets, lengths, hashes and slots; Csr's offsets, targets
  // and cursors; Bitset's words
  static_assert(fixedWidth<char>() && Region::holds<char>(), "Strings' blob");
  static_assert(fixedWidth<std::uint32_t>() && Region::holds<std::uint32_t>(), "offsets, lengths, hashes, slots, ids");
  static_assert(fixedWidth<Strings::NameId>(), "a NameId");
  static_assert(fixedWidth<std::uint64_t>() && Region::holds<std::uint64_t>(), "Bitset's words");
  // an Offset is four bytes of a fixed-width field in every build
  static_assert(sizeof(Offset<std::uint64_t>) == 4 && fixedWidth<decltype(Offset<char>{}.bytes)>(), "Offset");
  static_assert(Region::holds<Offset<std::uint32_t>>(), "an Offset in a row");
  // what the rule refuses
  static_assert(!Region::holds<int*>(), "a pointer");
  EXPECT_TRUE(Region::holds<std::uint32_t>());  // and once at run time, as the coverage gate asks
  EXPECT_FALSE(Region::holds<const char*>());
}
