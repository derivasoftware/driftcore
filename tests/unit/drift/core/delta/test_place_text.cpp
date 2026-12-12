#include <gtest/gtest.h>

#include <string>

#include "drift/core/delta/PlaceText.hpp"
#include "drift/core/memory/Strings.hpp"

namespace {

using drift::core::delta::PlaceText;
using drift::core::memory::Strings;

std::string roundTrip(Strings& names, const std::string& text, bool place) {
  std::string buffer;
  return std::string(PlaceText::text(names, PlaceText::intern(names, text, place), buffer));
}

TEST(TestPlaceText, APlaceIsHeldAsItsPathOnceAndItsLineAndColumn) {
  Strings names;
  EXPECT_EQ(roundTrip(names, "design/ds/delta.ds:120:7", true), "design/ds/delta.ds:120:7");
  const std::uint32_t before = names.size();
  EXPECT_EQ(roundTrip(names, "design/ds/delta.ds:121:7", true), "design/ds/delta.ds:121:7");
  EXPECT_EQ(names.size(), before + 1);  // the path was held already: only the new place
  EXPECT_NE(names.find("design/ds/delta.ds"), Strings::none());
  EXPECT_EQ(names.find("design/ds/delta.ds:121:7"), Strings::none());
}

TEST(TestPlaceText, AnyOtherTextIsHeldAsItIs) {
  Strings names;
  for (const char* text : {"a.ds:3", "a.ds:x:5", ":3:5", "a.ds:3:", "plain", "", "c:\\x:1:2"}) {
    EXPECT_EQ(roundTrip(names, text, true), text) << text;
  }
  EXPECT_NE(names.find("a.ds:3"), Strings::none());
  EXPECT_EQ(roundTrip(names, "a.ds:3:5", false), "a.ds:3:5");  // not marked a place: held whole
  EXPECT_NE(names.find("a.ds:3:5"), Strings::none());
}

TEST(TestPlaceText, ATextBeginningWithAMarkComesBackAsGiven) {
  Strings names;
  for (const std::string text : {std::string("\x01x"), std::string("\x02y:1:2"), std::string(1, '\x02')})
    EXPECT_EQ(roundTrip(names, text, true), text);
}

TEST(TestPlaceText, APlacesFileIsItsPathAndAnyOtherTextIsWhole) {
  EXPECT_EQ(PlaceText::file("design/ds/delta.ds:120:7"), "design/ds/delta.ds");
  EXPECT_EQ(PlaceText::file("a.ds:3"), "a.ds:3");
  EXPECT_EQ(PlaceText::file("plain"), "plain");
}

TEST(TestPlaceText, TwoHeldPlacesNameTheSameFileByTheirPaths) {
  Strings names;
  const std::uint32_t here = PlaceText::intern(names, "a.ds:3:1", true);
  const std::uint32_t below = PlaceText::intern(names, "a.ds:9:4", true);
  const std::uint32_t there = PlaceText::intern(names, "b.ds:3:1", true);
  const std::uint32_t plain = PlaceText::intern(names, "a.ds", true);
  EXPECT_TRUE(PlaceText::sameFile(names, here, below));
  EXPECT_FALSE(PlaceText::sameFile(names, here, there));
  EXPECT_FALSE(PlaceText::sameFile(names, here, plain));  // a place and a text that is none
  EXPECT_TRUE(PlaceText::sameFile(names, plain, plain));
}

}  // namespace
