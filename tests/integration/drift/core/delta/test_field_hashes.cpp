#include <gtest/gtest.h>

#include <string>

#include "drift/core/delta/FieldClasses.hpp"
#include "drift/core/delta/FieldHash.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::FieldClasses;
using drift::core::delta::FieldHash;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// One version of a small model as facts: a class with its operation, written in the order given.
void fill(FactBase& facts, bool reversed, const std::string& name, const std::string& line) {
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("operation", Perspective::Static, Containment::Ordered);
  facts.field("class", "title", FieldClass::Prose);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.field("operation", "signature", FieldClass::Semantic);
  facts.field("operation", "returns", FieldClass::Derived);
  facts.entity("shop::Cart", "class", "shop");
  facts.entity("shop::Cart.total", "operation", "shop::Cart");
  if (reversed) {
    facts.value("shop::Cart.total", "returns", "Money");
    facts.value("shop::Cart.total", "signature", "total() -> Money");
    facts.value("shop::Cart", "at", "cart.ds:" + line);
    facts.value("shop::Cart", "title", name);
  } else {
    facts.value("shop::Cart", "title", name);
    facts.value("shop::Cart", "at", "cart.ds:" + line);
    facts.value("shop::Cart.total", "signature", "total() -> Money");
    facts.value("shop::Cart.total", "returns", "Money");
  }
  facts.seal();
}

/// Two versions read apart, their texts held by two bases: an entity whose fields did not change hashes alike in both
/// whatever order they were written; one moved changes only its cosmetic hash; one retitled changes its content hash
/// and not its semantic one (REQ-01405-1).
// @verifies VER-01405-1
TEST(TestFieldHashes, TwoVersionsCompareEntityByEntityAcrossTwoBases) {
  FactBase before, moved, retitled;
  fill(before, false, "A cart", "1");
  fill(moved, true, "A cart", "7");
  fill(retitled, true, "The cart", "1");
  const auto hash = [](const FactBase& facts, const char* key, FieldClasses classes) {
    return FieldHash::of(facts, facts.entityOf(key), classes);
  };
  EXPECT_EQ(hash(before, "shop::Cart.total", FieldClasses::all()), hash(moved, "shop::Cart.total", FieldClasses::all()));
  EXPECT_EQ(hash(before, "shop::Cart", FieldClasses::content()), hash(moved, "shop::Cart", FieldClasses::content()));
  EXPECT_NE(hash(before, "shop::Cart", FieldClasses::cosmetic()), hash(moved, "shop::Cart", FieldClasses::cosmetic()));
  EXPECT_NE(hash(before, "shop::Cart", FieldClasses::content()), hash(retitled, "shop::Cart", FieldClasses::content()));
  EXPECT_EQ(hash(before, "shop::Cart", FieldClasses::semantic()), hash(retitled, "shop::Cart", FieldClasses::semantic()));
  EXPECT_EQ(hash(before, "shop::Cart", FieldClasses::cosmetic()), hash(retitled, "shop::Cart", FieldClasses::cosmetic()));
}

}  // namespace
