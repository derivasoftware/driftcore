#include <gtest/gtest.h>

#include "drift/core/kind/Base.hpp"

namespace {

using drift::core::kind::Base;
using drift::core::kind::BaseRelation;

/// A kind's id is its domain's number in the high half and its index in the low half.
TEST(TestKindId, ADomainsNumberIsTheHighHalfAndItsIndexTheLow) {
  EXPECT_EQ(drift::core::kind::kindId(7, 42), (7u << 16) | 42u);
  EXPECT_EQ(drift::core::kind::kindId(0xFFFF, 0xFFFF), 0xFFFFFFFFu);
  EXPECT_EQ(drift::core::kind::kindId(0, 0), 0u);
}

TEST(TestDomainOf, TheDomainIsReadBackFromTheId) {
  EXPECT_EQ(drift::core::kind::domainOf(drift::core::kind::kindId(7, 42)), 7);
  EXPECT_EQ(drift::core::kind::domainOf(drift::core::kind::kindId(0xFFFF, 0)), 0xFFFF);
}

TEST(TestIndexOf, TheIndexIsReadBackFromTheId) {
  EXPECT_EQ(drift::core::kind::indexOf(drift::core::kind::kindId(7, 42)), 42);
  EXPECT_EQ(drift::core::kind::indexOf(drift::core::kind::kindId(3, 0xFFFF)), 0xFFFF);
}

TEST(TestText, AKindIdIsWrittenAsDomainColonIndex) {
  EXPECT_EQ(drift::core::kind::text(drift::core::kind::kindId(7, 42)), "7:42");
  EXPECT_EQ(drift::core::kind::text(drift::core::kind::id(Base::Entity)), "0:0");
}

/// The core's bases are domain 0, at the index their place names.
TEST(TestId, TheBasesAreTheCoresDomainAtTheirPlace) {
  EXPECT_EQ(drift::core::kind::id(Base::Entity), drift::core::kind::kindId(drift::core::kind::kCore, 0));
  EXPECT_EQ(drift::core::kind::id(Base::View), drift::core::kind::kindId(drift::core::kind::kCore, 11));
  EXPECT_EQ(drift::core::kind::id(BaseRelation::Traces), drift::core::kind::kindId(drift::core::kind::kCore, 3));
  EXPECT_EQ(drift::core::kind::domainOf(drift::core::kind::id(Base::Step)), drift::core::kind::kCore);
}

}  // namespace
