#include <gtest/gtest.h>

#include <type_traits>

#include "drift/core/kind/Bases.hpp"

namespace {

namespace k = drift::core::kind;

/// A domain written in C++ declares a kind by inheriting a base, one parent each, as the kind table has them.
struct Class : k::Classifier {
  bool abstract = false;
};

template <typename Kind, typename Base>
constexpr bool isA() {
  return std::is_base_of<Base, Kind>::value;
}

TEST(TestEntity, EveryBaseIsAnEntityAndCarriesItsIdNameAndScope) {
  static_assert(isA<k::Structure, k::Entity>() && isA<k::Artefact, k::Entity>() && isA<k::Behaviour, k::Entity>() &&
                    isA<k::Logic, k::Entity>() && isA<k::View, k::Entity>(),
                "the five categories are entities");
  Class c;
  c.id = k::Id("shop::Cart");
  c.name = "Cart";
  c.scope = "shop";
  EXPECT_EQ(c.id, k::Id("shop::Cart"));
  EXPECT_EQ(c.name, "Cart");
  EXPECT_EQ(c.scope, "shop");
  EXPECT_FALSE(c.abstract);
}

TEST(TestStructure, ContainerClassifierAndFeatureAreStructure) {
  static_assert(isA<k::Container, k::Structure>() && isA<k::Classifier, k::Structure>() &&
                    isA<k::Feature, k::Structure>(),
                "under structure");
  static_assert(!isA<k::Behaviour, k::Structure>(), "a behaviour is no structure");
  SUCCEED();
}

TEST(TestContainer, AContainerIsAStructureAndNoClassifier) {
  static_assert(isA<k::Container, k::Structure>() && !isA<k::Container, k::Classifier>(), "a container");
  EXPECT_TRUE(k::Container().id.empty());
}

TEST(TestClassifier, ADomainsClassIsAClassifierAStructureAndAnEntityAndNoArtefact) {
  static_assert(isA<Class, k::Classifier>() && isA<Class, k::Structure>() && isA<Class, k::Entity>(), "a class");
  static_assert(!isA<Class, k::Artefact>(), "and no artefact");
  EXPECT_TRUE(Class().id.empty());
}

TEST(TestFeature, PropertyAndOperationAreFeatures) {
  static_assert(isA<k::Property, k::Feature>() && isA<k::Operation, k::Feature>(), "under feature");
  EXPECT_TRUE(k::Feature().name.empty());
}

TEST(TestProperty, APropertyIsAFeatureAndNoOperation) {
  static_assert(isA<k::Property, k::Feature>() && !isA<k::Property, k::Operation>(), "a property");
  EXPECT_TRUE(k::Property().scope.empty());
}

TEST(TestOperation, AnOperationIsAFeatureAndNoProperty) {
  static_assert(isA<k::Operation, k::Feature>() && !isA<k::Operation, k::Property>(), "an operation");
  EXPECT_TRUE(k::Operation().name.empty());
}

TEST(TestArtefact, AnArtefactCarriesItsStatusRevisionAndText) {
  k::Artefact a;
  a.status = "APPROVED";
  a.revision = "1";
  a.text = "The system shall.";
  EXPECT_EQ(a.status, "APPROVED");
  EXPECT_EQ(a.revision, "1");
  EXPECT_EQ(a.text, "The system shall.");
  EXPECT_TRUE(a.id.empty());
}

TEST(TestBehaviour, AStepIsABehaviour) {
  static_assert(isA<k::Step, k::Behaviour>() && !isA<k::Behaviour, k::Step>(), "a step under behaviour");
  EXPECT_TRUE(k::Behaviour().id.empty());
}

TEST(TestStep, AStepIsABehaviourAndAnEntity) {
  static_assert(isA<k::Step, k::Behaviour>() && isA<k::Step, k::Entity>(), "a step");
  EXPECT_TRUE(k::Step().name.empty());
}

TEST(TestLogic, LogicIsAnEntityAndNoStructure) {
  static_assert(isA<k::Logic, k::Entity>() && !isA<k::Logic, k::Structure>(), "logic");
  EXPECT_TRUE(k::Logic().id.empty());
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

}  // namespace
