// The property harness itself (tests/support/Property.hpp): a planted defect is found, reproduced from its seed, and
// shrunk to the steps that cause it; a correct type passes. Without this, a driver that never fails proves nothing.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <new>
#include <string>
#include <vector>

#include "../../../../support/Property.hpp"

namespace {

using drift::core::test::Mismatch;
using drift::core::test::replay;
using drift::core::test::Rng;
using drift::core::test::run;
using drift::core::test::Settings;
using drift::core::test::shrink;
using drift::core::test::Step;

/// A stack that loses its value when it is pushed onto past depth 5 after a pop: a defect that needs a few steps
/// in the right order to show.
template <bool kBroken>
class StackDriver {
 public:
  static constexpr const char* name = "Stack";
  static void failAt(std::size_t) {}
  Step draw(Rng& rng) { return Step{static_cast<std::uint8_t>(rng() % 2), rng() % 1000, 0, 0}; }
  void apply(const Step& s) {
    if (s.kind % 2 == 0) {
      const bool lose = kBroken && popped_ && model_.size() >= 5;
      model_.push_back(s.a);
      stack_.push_back(lose ? s.a + 1 : s.a);
    } else if (!model_.empty()) {
      model_.pop_back();
      stack_.pop_back();
      popped_ = true;
    }
  }
  void verify() {
    if (stack_ != model_) throw Mismatch("the stack differs from its model");
  }
  static std::string describe(const Step& s) { return s.kind % 2 == 0 ? "push " + std::to_string(s.a) : "pop"; }

 private:
  std::vector<std::uint64_t> stack_, model_;
  bool popped_ = false;
};

/// A stack whose push takes a block from a counting source that fails on request: the strong one asks for the block
/// before it changes anything, the weak one after it has already grown.
template <bool kStrong>
class FailingStackDriver {
 public:
  static constexpr const char* name = "FailingStack";
  static void failAt(std::size_t nth) { failAt_ = nth; }
  Step draw(Rng& rng) { return Step{0, rng() % 1000, 0, 0}; }
  void apply(const Step& s) {
    if (kStrong) take();
    stack_.push_back(s.a);
    if (!kStrong) take();
    model_.push_back(s.a);
  }
  void verify() {
    if (stack_ != model_) throw Mismatch("the stack differs from its model");
  }
  static std::string describe(const Step& s) { return "push " + std::to_string(s.a); }

 private:
  static void take() {
    if (failAt_ != 0 && --failAt_ == 0) throw std::bad_alloc();
  }
  static inline std::size_t failAt_ = 0;
  std::vector<std::uint64_t> stack_, model_;
};

TEST(PropertyHarness, AnOperationThatFailsBeforeItChangesAnythingPasses) {
  EXPECT_EQ((run<FailingStackDriver<true>>(Settings{5, 300, 64, 4})), "");
}

TEST(PropertyHarness, AnOperationThatChangesTheObjectBeforeItFailsIsFound) {
  const std::string report = run<FailingStackDriver<false>>(Settings{5, 300, 64, 4});
  EXPECT_NE(report.find("differs from its model"), std::string::npos) << report;
}

TEST(PropertyHarness, ACorrectTypePasses) {
  EXPECT_EQ((run<StackDriver<false>>(Settings{7, 20000, 64})), "");
}

TEST(PropertyHarness, APlantedDefectIsFoundAndNamedWithItsSeed) {
  const std::string report = run<StackDriver<true>>(Settings{7, 20000, 1});
  EXPECT_NE(report.find("seed 7"), std::string::npos) << report;
  EXPECT_NE(report.find("shortest failing sequence"), std::string::npos) << report;
}

TEST(PropertyHarness, TheSameSeedFailsTheSameWay) {
  EXPECT_EQ((run<StackDriver<true>>(Settings{11, 5000, 1})), (run<StackDriver<true>>(Settings{11, 5000, 1})));
}

TEST(PropertyHarness, AFailureShrinksToTheStepsThatCauseIt) {
  // a push, a pop, then pushes up to depth 5 and one more: seven steps at least, and shrinking reaches that
  std::vector<Step> steps;
  Rng rng(3);
  StackDriver<true> d;
  for (int i = 0; i < 400; ++i) steps.push_back(d.draw(rng));
  ASSERT_NE(replay<StackDriver<true>>(steps), "");
  const std::vector<Step> shortest = shrink<StackDriver<true>>(steps);
  EXPECT_NE(replay<StackDriver<true>>(shortest), "");
  EXPECT_LE(shortest.size(), 8u);
}

TEST(PropertyHarness, AnySequenceOfStepsIsLegal) {
  // the fuzzer's bytes and a shrunk sequence are any steps at all: a pop on an empty stack is ignored, not a failure
  EXPECT_EQ(replay<StackDriver<false>>({Step{1}, Step{1}, Step{0, 4}, Step{1}, Step{1}}), "");
}

}  // namespace
