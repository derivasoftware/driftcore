#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/NeighbourVote.hpp"
#include "drift/core/delta/NoHints.hpp"
#include "drift/core/delta/Vote.hpp"
#include "drift/core/exec/Slots.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::LadderSide;
using drift::core::delta::NeighbourVote;
using drift::core::delta::NoHints;
using drift::core::delta::Vote;
using drift::core::exec::Slots;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;

void declare(FactBase& f) {
  f.kind("package", Perspective::Static, Containment::Keyed);
  f.kind("class", Perspective::Static, Containment::Keyed);
  f.relationKind("uses", false);
}

// The vote of "p::Old" against the after side, with every entity of the same key paired as anchors.
Vote voteOf(const FactBase& before, const FactBase& after, const std::string& voter) {
  const NoHints hints;
  const LadderSide a(before, hints, drift::core::delta::Side::Before);
  const LadderSide b(after, hints, drift::core::delta::Side::After);
  std::vector<std::uint32_t> pairBefore(before.entities(), FactBase::none());
  std::vector<std::uint8_t> pairedAfter(after.entities(), 0);
  for (auto x : a.entities()) {
    const auto y = b.rowOf(a.key(x));
    if (y != FactBase::none()) {
      pairBefore[x] = y;
      pairedAfter[y] = 1;
    }
  }
  NeighbourVote::Index index;
  for (auto y : b.entities()) {
    if (pairedAfter[y]) continue;
    for (auto nb = b.neighboursBegin(y); nb != b.neighboursEnd(y); ++nb) {
      if (pairedAfter[nb->other]) index.emplace_back(nb->relation, nb->direction, nb->other, y);
    }
  }
  std::sort(index.begin(), index.end());
  const std::vector<std::uint32_t> voters = {a.rowOf(voter)};
  Slots<Vote> votes(1);
  NeighbourVote(a, b, hints, pairBefore, index, voters, votes).run(0, 0);
  return votes.at(0);
}

/// Two anchors shared elect the candidate, counting the candidates seen (REQ-01473-1).
TEST(TestNeighbourVote, TwoAnchorsElectTheCandidate) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::User", "class", "p");
  a.entity("p::Old", "class", "p");
  a.entity("p::Other", "class", "p");
  a.relation("uses", "p::User", "p::Old", "");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("p::User", "class", "p");
  b.entity("p::New", "class", "p");
  b.entity("p::Spare", "class", "p");
  b.relation("uses", "p::User", "p::New", "");
  b.seal();
  const Vote v = voteOf(a, b, "p::Old");
  ASSERT_NE(v.after, Vote::kNone);
  EXPECT_EQ(b.key(v.after), "p::New");
  EXPECT_EQ(v.anchors, 2u);   // its package and its user
  EXPECT_EQ(v.candidates, 2u);  // p::New, p::Spare (the package alone)
}

/// One anchor with no name in common elects nothing; two candidates with the same evidence are a tie (REQ-01473-1).
TEST(TestNeighbourVote, OneAnchorWithoutTheNameOrATieElectsNothing) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::Old", "class", "p");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("p::New", "class", "p");
  b.seal();
  EXPECT_EQ(voteOf(a, b, "p::Old").after, Vote::kNone);
  FactBase c;
  declare(c);
  c.entity("p", "package", "");
  c.entity("p::User", "class", "p");
  c.entity("p::X", "class", "p");
  c.entity("p::Y", "class", "p");
  c.relation("uses", "p::User", "p::X", "");
  c.relation("uses", "p::User", "p::Y", "");
  c.seal();
  FactBase d;
  declare(d);
  d.entity("p", "package", "");
  d.entity("p::User", "class", "p");
  d.entity("p::Old", "class", "p");
  d.relation("uses", "p::User", "p::Old", "");
  d.seal();
  EXPECT_EQ(voteOf(d, c, "p::Old").after, Vote::kNone);
}

}  // namespace
