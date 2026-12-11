#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/delta/FindingCauses.hpp"
#include "drift/core/delta/FindingChange.hpp"
#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/facts/Frame.hpp"

namespace {

using drift::core::delta::EntityChange;
using drift::core::delta::FindingCauses;
using drift::core::delta::FindingChange;
using drift::core::delta::ModelDelta;
using drift::core::delta::RelationChange;
using drift::core::facts::Frame;
using Keys = std::vector<std::string>;

/// The four causes by name (REQ-01480-2).
TEST(TestFindingCauses, EachCauseHasItsName) {
  EXPECT_EQ(FindingCauses::causeOf(true, false), "facts");
  EXPECT_EQ(FindingCauses::causeOf(false, true), "engine");
  EXPECT_EQ(FindingCauses::causeOf(true, true), "both");
  EXPECT_EQ(FindingCauses::causeOf(false, false), "unexplained");
}

/// The fact delta is the entities added, removed and changed and the ends of the relations added and removed; a move
/// is not in it; the engine changed when the tool or its version did, not its revision or roots (REQ-01480-2).
TEST(TestFindingCauses, TheKeysOfTheFactDeltaAndTheFramesGiveEachFindingItsCause) {
  ModelDelta delta;
  delta.added = {"p::N"};
  delta.removed = {"p::R"};
  delta.changed = {EntityChange{"p::C", "class", {"title"}}};
  delta.moved = {"p::M"};
  delta.relationsAdded = {RelationChange{"uses", "p::F", "p::T", "", false, 1}};
  delta.findingsAdded = {FindingChange{"W", "warning", "p::T", "t", {"p::T", "p::N", "p::X"}},
                         FindingChange{"W", "warning", "p::M", "m", {"p::M"}}};
  delta.findingsRemoved = {FindingChange{"W", "warning", "", "r", {"p::R", "p::C"}}};
  const Frame one{"tool", "1.0", "abc", {"p"}};
  FindingCauses::attribute(delta, one, Frame{"tool", "1.0", "def", {"p", "q"}});
  EXPECT_EQ(delta.findingsAdded[0].cause, "facts");
  EXPECT_EQ(delta.findingsAdded[0].keys, (Keys{"p::N", "p::T"}));
  EXPECT_EQ(delta.findingsAdded[1].cause, "unexplained");
  EXPECT_EQ(delta.findingsRemoved[0].keys, (Keys{"p::C", "p::R"}));
  FindingCauses::attribute(delta, one, Frame{"other", "1.0", "abc", {"p"}});
  EXPECT_EQ(delta.findingsAdded[1].cause, "engine");
  EXPECT_EQ(delta.findingsAdded[0].cause, "both");
}

}  // namespace
