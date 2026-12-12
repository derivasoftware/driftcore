#include <gtest/gtest.h>

#include <string>

#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/delta/Tick.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/Frame.hpp"
#include "drift/core/viewer/DeltaOverlay.hpp"

namespace {

using drift::core::delta::ModelDelta;
using drift::core::delta::Tick;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;
using drift::core::viewer::DeltaOverlay;

/// Each perspective has its word (REQ-01483-1).
TEST(TestDeltaOverlay, EachPerspectiveHasItsWord) {
  EXPECT_EQ(DeltaOverlay::perspectiveName(Perspective::Static), "static");
  EXPECT_EQ(DeltaOverlay::perspectiveName(Perspective::Dynamic), "dynamic");
  EXPECT_EQ(DeltaOverlay::perspectiveName(Perspective::Logic), "logic");
  EXPECT_EQ(DeltaOverlay::perspectiveName(Perspective::View), "view");
}

/// A key a delta names that neither version holds keeps only its key and mark, and is counted under no perspective;
/// the ticks come back as given, the one after counted (REQ-01483-1).
TEST(TestDeltaOverlay, AKeyNoVersionHoldsKeepsItsKeyAndMark) {
  FactBase empty;
  empty.frame(drift::core::facts::Frame{"tool", "1.0", "", {}});
  empty.seal();
  ModelDelta delta;
  delta.added = {"x"};
  delta.removed = {"y"};
  const DeltaOverlay overlay = DeltaOverlay::of(empty, empty, delta, nullptr, Tick{"a"}, Tick{"b", "t"});
  ASSERT_EQ(overlay.marks().size(), 2u);
  EXPECT_EQ(overlay.marks()[0].key, "x");
  EXPECT_EQ(overlay.marks()[0].mark, "added");
  EXPECT_EQ(overlay.marks()[0].kind, "");
  EXPECT_EQ(overlay.marks()[1].mark, "removed");
  EXPECT_EQ(overlay.from().revision, "a");
  EXPECT_EQ(overlay.to().title, "t");
  EXPECT_EQ(overlay.to().counts, (std::vector<std::pair<std::string, std::uint32_t>>{{"added", 1}, {"removed", 1}}));
  EXPECT_TRUE(overlay.to().perspectives.empty());
}

}  // namespace
