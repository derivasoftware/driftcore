#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <type_traits>

#include "drift/core/kind/Bases.hpp"
#include "drift/core/kind/KindTable.hpp"

namespace {

namespace k = drift::core::kind;
using k::Base;
using k::KindTable;

/// Two domains extend the core, each loaded first in turn (METADOMAIN-2 §1): every kind is found by its qualified
/// name whatever place the load order gave it, the rules' question (is it a classifier? an artefact?) has the same
/// answer, and a name declared twice or a parent the table does not hold is refused, naming it.
TEST(TestKindTable, TwoDomainsOnTheBasesAnswerByNameAlikeInEitherOrderAndRefuseByName) {
  for (const bool designFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto design = [&] {
      t.add("design::class", "classifier", {"abstract"});
      t.add("design::method", "operation");
      t.add("design::requirement", "artefact", {"level"});
      t.add("design::system-requirement", "design::requirement");
    };
    const auto flow = [&] {
      t.add("flow::stage", "container");
      t.add("flow::activity", "step");
    };
    if (designFirst) { design(); flow(); } else { flow(); design(); }
    const auto sreq = *t.idOf("design::system-requirement");
    const auto activity = *t.idOf("flow::activity");
    EXPECT_EQ(t.nameOf(sreq), "design::system-requirement");
    EXPECT_TRUE(t.isA(sreq, Base::Artefact));
    EXPECT_TRUE(t.isA(sreq, *t.idOf("design::requirement")));
    EXPECT_TRUE(t.declares(sreq, "level"));
    EXPECT_TRUE(t.declares(sreq, "status"));
    EXPECT_TRUE(t.isA(activity, Base::Behaviour));
    EXPECT_FALSE(t.isA(activity, Base::Structure));
    EXPECT_EQ(t.descendantsOf(k::id(Base::Structure)).size(), 9u);  // six bases from structure down, and class, method, stage
    try {
      t.add("design::class", "classifier");
      FAIL() << "a name added twice";
    } catch (const std::invalid_argument& e) {
      EXPECT_NE(std::string(e.what()).find("design::class"), std::string::npos) << e.what();
    }
    try {
      t.add("flow::gate", "flow::nothing");
      FAIL() << "a parent the table does not hold";
    } catch (const std::invalid_argument& e) {
      EXPECT_NE(std::string(e.what()).find("flow::nothing"), std::string::npos) << e.what();
    }
  }
}

/// A domain written in C++ and the kind table say the same tree: each base type is-a another exactly when the table
/// says its kind is.
TEST(TestKindTable, TheBaseTypesAndTheTableSayTheSameTree) {
  const KindTable t = KindTable::entities();
  const auto same = [&](bool typed, Base kind, Base base) { EXPECT_EQ(typed, t.isA(k::id(kind), base)); };
  same(std::is_base_of<k::Structure, k::Container>::value, Base::Container, Base::Structure);
  same(std::is_base_of<k::Structure, k::Classifier>::value, Base::Classifier, Base::Structure);
  same(std::is_base_of<k::Feature, k::Property>::value, Base::Property, Base::Feature);
  same(std::is_base_of<k::Feature, k::Operation>::value, Base::Operation, Base::Feature);
  same(std::is_base_of<k::Entity, k::Artefact>::value, Base::Artefact, Base::Entity);
  same(std::is_base_of<k::Behaviour, k::Step>::value, Base::Step, Base::Behaviour);
  same(std::is_base_of<k::Entity, k::Logic>::value, Base::Logic, Base::Entity);
  same(std::is_base_of<k::Entity, k::View>::value, Base::View, Base::Entity);
  same(std::is_base_of<k::Structure, k::Behaviour>::value, Base::Behaviour, Base::Structure);
  same(std::is_base_of<k::Classifier, k::Container>::value, Base::Container, Base::Classifier);
  same(std::is_base_of<k::Artefact, k::Logic>::value, Base::Logic, Base::Artefact);
}

}  // namespace
