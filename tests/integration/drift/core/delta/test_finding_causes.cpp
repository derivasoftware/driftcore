// @verifies VER-01480-2
#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/Merge.hpp"
#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/Print.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/Frame.hpp"

namespace {

using drift::core::delta::Correspondence;
using drift::core::delta::Merge;
using drift::core::delta::ModelDelta;
using drift::core::delta::Pair;
using drift::core::delta::Print;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using Keys = std::vector<std::string>;

/// One finding as a tool writes it: code, severity, subject, bound keys and message.
struct Written {
  std::string code;
  std::string severity;
  std::string subject;
  Keys bound;
  std::string message;
};

/// A version: classes in a package, each with a title and where it is written, its findings, checked by `engine`.
Print version(const std::vector<std::pair<std::string, std::string>>& classes, const std::vector<Written>& findings,
              const std::string& engine = "1.0", const std::string& at = "a.ds:1") {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.entity("p", "package", "");
  for (const auto& [key, title] : classes) {
    facts.entity(key, "class", "p");
    facts.value(key, "title", title), facts.value(key, "at", at);
  }
  for (const Written& f : findings) {
    const std::vector<std::string_view> bound(f.bound.begin(), f.bound.end());
    facts.finding(f.code, f.severity, f.subject, bound, f.message, "a.ds:9");
  }
  facts.frame(Frame{"tool", engine, "", {"p"}});
  facts.seal();
  return Print(facts);
}

/// A finding that appears with a fact it binds has the written facts as its cause, naming the keys of the fact delta it
/// binds; one that appears over the same facts checked by another engine has the engine as its cause; both, both
/// (REQ-01480-2).
TEST(TestFindingCauses, AFindingThatAppearsIsPutDownToTheFactsItBindsOrToTheEngine) {
  const Print was = version({{"p::A", "A"}}, {});
  const Written onB{"W-B", "warning", "p::B", {"p::B", "p::A"}, "B"};
  const ModelDelta facts = Print::diff(was, version({{"p::A", "A"}, {"p::B", "B"}}, {onB}));
  ASSERT_EQ(facts.findingsAdded.size(), 1u);
  EXPECT_EQ(facts.findingsAdded[0].cause, "facts");
  EXPECT_EQ(facts.findingsAdded[0].keys, (Keys{"p::B"}));  // A is bound but did not change

  const Written onA{"W-A", "warning", "p::A", {"p::A"}, "A"};
  const ModelDelta engine = Print::diff(was, version({{"p::A", "A"}}, {onA}, "2.0"));
  ASSERT_EQ(engine.findingsAdded.size(), 1u);
  EXPECT_EQ(engine.findingsAdded[0].cause, "engine");
  EXPECT_TRUE(engine.findingsAdded[0].keys.empty());

  const ModelDelta both = Print::diff(was, version({{"p::A", "A"}, {"p::B", "B"}}, {onB}, "2.0"));
  ASSERT_EQ(both.findingsAdded.size(), 1u);
  EXPECT_EQ(both.findingsAdded[0].cause, "both");
}

/// A finding that goes with the fact it bound is put down to it; one that appears with no fact of it changed, under the
/// same engine, is unexplained, and so is one whose entity only moved: a finding has no place (REQ-01480-2).
TEST(TestFindingCauses, AFindingWithNoChangedFactAndTheSameEngineIsUnexplained) {
  const Written onB{"W-B", "warning", "p::B", {"p::B"}, "B"};
  const ModelDelta gone = Print::diff(version({{"p::A", "A"}, {"p::B", "B"}}, {onB}), version({{"p::A", "A"}}, {}));
  ASSERT_EQ(gone.findingsRemoved.size(), 1u);
  EXPECT_EQ(gone.findingsRemoved[0].cause, "facts");
  EXPECT_EQ(gone.findingsRemoved[0].keys, (Keys{"p::B"}));

  const Written onA{"W-A", "warning", "p::A", {"p::A"}, "A"};
  const ModelDelta moved = Print::diff(version({{"p::A", "A"}}, {}), version({{"p::A", "A"}}, {onA}, "1.0", "a.ds:7"));
  ASSERT_EQ(moved.moved, (Keys{"p::A"}));
  ASSERT_EQ(moved.findingsAdded.size(), 1u);
  EXPECT_EQ(moved.findingsAdded[0].cause, "unexplained");
}

/// A finding is its code, subject and bound keys: the same one in other words or at another severity is changed, with
/// what it said before, never gone and new (REQ-01481-1).
// @verifies VER-01481-1
TEST(TestFindingCauses, AFindingSaidOtherwiseIsChangedNotGoneAndNew) {
  const Written was{"W-A", "warning", "p::A", {"p::A"}, "A is odd"};
  const Written is{"W-A", "error", "p::A", {"p::A"}, "A is wrong"};
  const ModelDelta delta = Print::diff(version({{"p::A", "A"}}, {was}), version({{"p::A", "A"}}, {is}, "2.0"));
  EXPECT_TRUE(delta.findingsAdded.empty());
  EXPECT_TRUE(delta.findingsRemoved.empty());
  ASSERT_EQ(delta.findingsChanged.size(), 1u);
  EXPECT_EQ(delta.findingsChanged[0].message, "A is wrong");
  EXPECT_EQ(delta.findingsChanged[0].severity, "error");
  EXPECT_EQ(delta.findingsChanged[0].wasMessage, "A is odd");
  EXPECT_EQ(delta.findingsChanged[0].wasSeverity, "warning");
  EXPECT_EQ(delta.findingsChanged[0].cause, "engine");
}

/// Through the ladder's pairs, a finding whose entity was renamed follows it, neither gone nor new; without them it
/// goes and comes, each put down to the renamed keys (DS-1040).
TEST(TestFindingCauses, AFindingFollowsItsEntityThroughTheLaddersPairs) {
  const Print was = version({{"p::A", "A"}}, {{"W-A", "warning", "p::A", {"p::A"}, "A"}});
  const Print is = version({{"p::Z", "A"}}, {{"W-A", "warning", "p::Z", {"p::Z"}, "A"}});
  const Correspondence renamed({Pair{"p", "p", 1}, Pair{"p::A", "p::Z", 2}}, {}, {});
  const ModelDelta followed = Print::diff(was, is, renamed);
  EXPECT_TRUE(followed.findingsAdded.empty());
  EXPECT_TRUE(followed.findingsRemoved.empty());
  EXPECT_TRUE(followed.findingsChanged.empty());

  const ModelDelta byKey = Print::diff(was, is);
  ASSERT_EQ(byKey.findingsAdded.size(), 1u);
  ASSERT_EQ(byKey.findingsRemoved.size(), 1u);
  EXPECT_EQ(byKey.findingsAdded[0].keys, (Keys{"p::Z"}));
  EXPECT_EQ(byKey.findingsRemoved[0].keys, (Keys{"p::A"}));
}

/// A finding's bound keys are a set: one of two candidates renamed to a name that sorts before the other is carried
/// through the ladder's pair, and the finding is the same one said otherwise, changed for a cause the facts give,
/// not gone and new (DS-1068, driftspec MR 235's native renamed _native).
TEST(TestFindingCauses, AFindingBindingTwoKeysFollowsOneRenamedThatSortsOtherwise) {
  const Print was = version({{"p::Live", "L"}, {"p::lsp", "W"}, {"p::native", "W"}},
                            {{"W-AMBIGUOUS", "warning", "p::Live", {"p::Live", "p::lsp", "p::native"}, "names p::lsp, p::native"}});
  const Print is = version({{"p::Live", "L"}, {"p::lsp", "W"}, {"p::_native", "W"}},
                           {{"W-AMBIGUOUS", "warning", "p::Live", {"p::Live", "p::_native", "p::lsp"}, "names p::_native, p::lsp"}});
  const Correspondence renamed({Pair{"p", "p", 1}, Pair{"p::Live", "p::Live", 1}, Pair{"p::lsp", "p::lsp", 1},
                                Pair{"p::native", "p::_native", 2}},
                               {}, {});
  const ModelDelta delta = Print::diff(was, is, renamed);
  EXPECT_TRUE(delta.findingsAdded.empty());
  EXPECT_TRUE(delta.findingsRemoved.empty());
  ASSERT_EQ(delta.findingsChanged.size(), 1u);
  EXPECT_EQ(delta.findingsChanged[0].cause, "facts");
  EXPECT_EQ(delta.findingsChanged[0].bound, (Keys{"p::Live", "p::_native", "p::lsp"}));
}

/// A finding on a member that moved up with others into one of their owners' ancestor, a merge of the ladder, follows
/// it as through a pair: the finding on the member before is the one on the member after.
TEST(TestFindingCauses, AFindingFollowsItsEntityThroughTheLaddersMerges) {
  const Print was = version({{"p::A", "x"}, {"p::B", "x"}}, {{"W-M", "warning", "p::A", {"p::A"}, "m"}});
  const Print is = version({{"p::M", "x"}}, {{"W-M", "warning", "p::M", {"p::M"}, "m"}});
  const Correspondence merged({Pair{"p", "p", 1}}, {}, {}, {Merge{{"p::A", "p::B"}, {"p::M"}}});
  const ModelDelta followed = Print::diff(was, is, merged);
  EXPECT_TRUE(followed.findingsAdded.empty());
  EXPECT_TRUE(followed.findingsRemoved.empty());
  EXPECT_TRUE(followed.findingsChanged.empty());
}

/// A finding's bound keys come back as they were written, whatever bytes a key holds: a colon, the unit separator.
// @verifies VER-01481-1
TEST(TestFindingCauses, ABoundKeyComesBackWhateverBytesItHolds) {
  const std::string odd = std::string("p::a\x1f") + "b:2";
  const Written onOdd{"W-O", "warning", odd, {odd, "p::c:d"}, "odd"};
  const ModelDelta delta = Print::diff(version({{"p::c:d", "C"}}, {}), version({{odd, "O"}, {"p::c:d", "C"}}, {onOdd}));
  ASSERT_EQ(delta.findingsAdded.size(), 1u);
  EXPECT_EQ(delta.findingsAdded[0].bound, (Keys{odd, "p::c:d"}));
  EXPECT_EQ(delta.findingsAdded[0].keys, (Keys{odd}));
}

}  // namespace
