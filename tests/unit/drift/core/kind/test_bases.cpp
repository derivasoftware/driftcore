#include <gtest/gtest.h>

#include <type_traits>

#include "drift/core/kind/Bases.hpp"

namespace {

namespace k = drift::core::kind;

/// A domain written in C++ declares a kind by inheriting one base and mixing in its traits.
struct Requirement : k::Static, k::Lifecycle {
  std::string level;
};

template <typename Kind, typename Base>
constexpr bool isA() {
  return std::is_base_of<Base, Kind>::value;
}

TEST(TestEntity, EveryBaseCarriesItsIdNameAndScope) {
  static_assert(isA<k::Static, k::Entity>() && isA<k::Dynamic, k::Entity>() && isA<k::Logic, k::Entity>() &&
                    isA<k::View, k::Entity>() && isA<k::FindingEntity, k::Entity>(),
                "every base carries an entity's identity");
  Requirement r;
  r.id = k::Id("REQ-00001-1");
  r.name = "REQ-00001-1";
  r.scope = "shop";
  EXPECT_EQ(r.id, k::Id("REQ-00001-1"));
  EXPECT_EQ(r.scope, "shop");
}

TEST(TestStatic, AStaticKindIsNoOtherBase) {
  static_assert(!isA<k::Static, k::Dynamic>() && !isA<k::Static, k::Logic>() && !isA<k::Static, k::View>(), "static");
  EXPECT_TRUE(k::Static().id.empty());
}

TEST(TestDynamic, ADynamicKindIsNoOtherBase) {
  static_assert(!isA<k::Dynamic, k::Static>() && !isA<k::Dynamic, k::Logic>(), "dynamic");
  EXPECT_TRUE(k::Dynamic().name.empty());
}

TEST(TestLogic, ALogicKindIsNoOtherBase) {
  static_assert(!isA<k::Logic, k::Static>() && !isA<k::Logic, k::Dynamic>(), "logic");
  EXPECT_TRUE(k::Logic().scope.empty());
}

TEST(TestView, AViewCarriesWhatItIncludesExcludesAndHowDeep) {
  k::View v;
  v.include = "shop";
  v.exclude = "shop::internal";
  v.depth = "2";
  EXPECT_EQ(v.include, "shop");
  EXPECT_EQ(v.exclude, "shop::internal");
  EXPECT_EQ(v.depth, "2");
}

TEST(TestFindingEntity, AFindingEntityIsNoPerspective) {
  static_assert(!isA<k::FindingEntity, k::Static>() && !isA<k::FindingEntity, k::Logic>(), "a finding");
  EXPECT_TRUE(k::FindingEntity().id.empty());
}

TEST(TestLifecycle, ALifecycleCarriesStatusRevisionAndTextBesideAnyBase) {
  static_assert(isA<Requirement, k::Static>() && isA<Requirement, k::Lifecycle>(), "a requirement");
  static_assert(!isA<k::Lifecycle, k::Entity>(), "a trait is no base");
  Requirement r;
  r.status = "APPROVED";
  r.revision = "1";
  r.text = "The system shall.";
  EXPECT_EQ(r.status, "APPROVED");
  EXPECT_EQ(r.revision, "1");
  EXPECT_EQ(r.text, "The system shall.");
}

}  // namespace
