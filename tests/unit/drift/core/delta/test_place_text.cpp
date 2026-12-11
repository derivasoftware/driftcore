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

}  // namespace
