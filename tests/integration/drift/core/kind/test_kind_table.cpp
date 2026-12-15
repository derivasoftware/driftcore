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

/// Two domains extend the core apart, each loaded first in turn: every kind keeps its id, the rules' question (is it
/// a classifier? an artefact?) has the same answer, and what the table refuses names the kind by its id.
TEST(TestKindTable, TwoDomainsOnTheBasesAnswerDescentAlikeInEitherOrderAndRefuseByName) {
  for (const bool designFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto design = [&] {
      t.add(k::kindId(1, 0), "class", "classifier", {"abstract"});
      t.add(k::kindId(1, 1), "method", "operation");
      t.add(k::kindId(1, 2), "requirement", "artefact", {"level"});
      t.add(k::kindId(1, 3), "system-requirement", "requirement");
    };
    const auto flow = [&] {
      t.add(k::kindId(7, 0), "stage", "container");
      t.add(k::kindId(7, 1), "activity", "step");
    };
    if (designFirst) { design(); flow(); } else { flow(); design(); }
    EXPECT_EQ(*t.idOf("system-requirement"), k::kindId(1, 3));
    EXPECT_EQ(*t.idOf("activity"), k::kindId(7, 1));
    EXPECT_TRUE(t.isA(k::kindId(1, 3), Base::Artefact));
    EXPECT_TRUE(t.declares(k::kindId(1, 3), "level"));
    EXPECT_TRUE(t.declares(k::kindId(1, 3), "status"));
    EXPECT_TRUE(t.isA(k::kindId(7, 1), Base::Behaviour));
    EXPECT_FALSE(t.isA(k::kindId(7, 1), Base::Structure));
    EXPECT_EQ(t.descendantsOf(k::id(Base::Structure)).size(), 9u);  // six bases from structure down, and class, method, stage
    try {
      t.add(k::kindId(1, 0), "struct", "classifier");
      FAIL() << "an id added twice";
    } catch (const std::invalid_argument& e) {
      EXPECT_NE(std::string(e.what()).find("1:0"), std::string::npos) << e.what();
    }
    EXPECT_THROW(t.add(k::kindId(9, 0), "orphan", k::kindId(9, 9)), std::invalid_argument);
    EXPECT_THROW(t.nameOf(k::kindId(9, 9)), std::out_of_range);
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
