#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/delta/LadderRun.hpp"
#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Correspondence;
using drift::core::delta::LadderRun;
using drift::core::delta::LadderSide;
using drift::core::delta::Rule;
using drift::core::exec::ExecutorFactory;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

void declare(FactBase& f) {
  f.kind("package", Perspective::Static, Containment::Keyed);
  f.kind("class", Perspective::Static, Containment::Keyed);
  f.kind("method", Perspective::Static, Containment::Keyed);
  f.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  f.kind("message", Perspective::Dynamic, Containment::Keyed);
  f.field("method", "signature", FieldClass::Semantic);
  f.field("message", "text", FieldClass::Semantic);
}

// A key's name is its last "::" segment, as a tool whose children live under their parent's key says.
class LastSegment : public drift::core::delta::IMatchHints {
 public:
  std::string name(std::string_view key, std::string_view) const override {
    const auto at = key.rfind("::");
    return std::string(at == std::string_view::npos ? key : key.substr(at + 2));
  }
  std::string lineage(std::string_view, std::string_view) const override { return {}; }
  bool related(std::string_view a, std::string_view b) const override { return a == b; }
};

// LastSegment, and A derives from Base.
class ADerivesFromBase : public LastSegment {
 public:
  bool inheritsFrom(std::string_view child, std::string_view ancestor) const override {
    return child == "p::A" && ancestor == "p::Base";
  }
};

Correspondence run(const FactBase& a, const FactBase& b, const drift::core::delta::IMatchHints& hints) {
  const LadderSide sa(a, hints, drift::core::delta::Side::Before);
  const LadderSide sb(b, hints, drift::core::delta::Side::After);
  const auto executor = ExecutorFactory::of(1);
  return LadderRun(sa, sb, hints, *executor).run();
}

Correspondence run(const FactBase& a, const FactBase& b) {
  const LastSegment hints;
  const LadderSide sa(a, hints, drift::core::delta::Side::Before);
  const LadderSide sb(b, hints, drift::core::delta::Side::After);
  const auto executor = ExecutorFactory::of(1);
  return LadderRun(sa, sb, hints, *executor).run();
}

/// A step keeps its key-pair only through alignment: a step whose position holds another text pairs by content, not
/// by key (REQ-01471-1).
TEST(TestLadderRun, LetsGoOfStepKeysAndRealignsThemByContent) {
  FactBase a;
  declare(a);
  a.entity("s", "sequence", "");
  a.entity("s::0", "message", "s");
  a.value("s::0", "text", "go");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("s", "sequence", "");
  b.entity("s::0", "message", "s");
  b.value("s::0", "text", "wait");
  b.entity("s::1", "message", "s");
  b.value("s::1", "text", "go");
  b.seal();
  const Correspondence c = run(a, b);
  EXPECT_EQ(c.afterOf("s::0"), std::optional<std::string_view>("s::1"));
  EXPECT_EQ(c.pairs()[1].rule, Rule::Aligned);
  EXPECT_EQ(c.unpairedAfter(), std::vector<std::string>{"s::0"});
}

/// A pair made by content carries its same-named children, which content alone would not pair (REQ-01473-1).
TEST(TestLadderRun, CarriesTheSameNamedChildrenOfAContentPair) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::A", "class", "p");
  a.entity("p::A::run", "method", "p::A");
  a.value("p::A::run", "signature", "() -> void");
  a.entity("p::A::stop", "method", "p::A");
  a.value("p::A::stop", "signature", "() -> void");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("p::Z", "class", "p");
  b.entity("p::Z::run", "method", "p::Z");
  b.value("p::Z::run", "signature", "() -> void");
  b.entity("p::Z::stop", "method", "p::Z");
  b.value("p::Z::stop", "signature", "() -> void");
  b.seal();
  const Correspondence c = run(a, b);
  // The methods hash alike, so neither is unique content: they pair because their class did, by name.
  const auto* cls = &c.pairs()[1];
  EXPECT_EQ(cls->before, "p::A");
  EXPECT_EQ(cls->after, "p::Z");
  EXPECT_EQ(cls->rule, Rule::Content);
  EXPECT_EQ(c.afterOf("p::A::run"), std::optional<std::string_view>("p::Z::run"));
  EXPECT_EQ(c.pairs()[2].rule, Rule::Carried);
  EXPECT_EQ(c.afterOf("p::A::stop"), std::optional<std::string_view>("p::Z::stop"));
}

/// Two versions alike pair every entity by its key, and leave nothing unpaired (REQ-01470-1).
TEST(TestLadderRun, PairsEveryKeyOfTwoVersionsAlike) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::A", "class", "p");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p::A", "class", "p");
  b.entity("p", "package", "");
  b.seal();
  const Correspondence c = run(a, b);
  ASSERT_EQ(c.pairs().size(), 2u);
  for (const auto& p : c.pairs()) {
    EXPECT_EQ(p.before, p.after);
    EXPECT_EQ(p.rule, Rule::Key);
  }
  EXPECT_TRUE(c.unpairedBefore().empty());
  EXPECT_TRUE(c.unpairedAfter().empty());
}

/// A member moved up from A to Base, which A derives from, pairs by the lifted rule once A is paired; with the tool
/// saying nothing of Base, it stays unpaired (REQ-01496-1).
TEST(TestLadderRun, LiftsAMemberMovedUpToWhatItsOwnerDerivesFrom) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::Base", "class", "p");
  a.entity("p::A", "class", "p");
  a.entity("p::A::lang", "method", "p::A");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("p::Base", "class", "p");
  b.entity("p::Base::lang", "method", "p::Base");
  b.entity("p::A", "class", "p");
  b.seal();
  const Correspondence lifted = run(a, b, ADerivesFromBase());
  EXPECT_EQ(lifted.afterOf("p::A::lang"), std::optional<std::string_view>("p::Base::lang"));
  EXPECT_TRUE(lifted.unpairedBefore().empty());
  const Correspondence none = run(a, b);
  EXPECT_EQ(none.afterOf("p::A::lang"), std::nullopt);
}

}  // namespace
