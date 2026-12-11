#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/emit/SinkFactory.hpp"

namespace {

using drift::core::delta::Correspondence;
using drift::core::delta::Merge;
using drift::core::delta::Pair;
using drift::core::delta::Rule;

Correspondence sample() {
  std::vector<Pair> pairs = {
      Pair{"b", "y", 2, Rule::Content, "identical content", true},
      Pair{"a", "z", 1, Rule::Key, "same key", false},
      Pair{"c", "x", 3, Rule::Lineage, "same lineage", false},
  };
  return Correspondence(std::move(pairs), {"q", "p"}, {"w", "v"});
}

/// The pairs come sorted by the key before, and each side's unpaired keys sorted, whatever order they were given in
/// (REQ-01470-1).
TEST(TestCorrespondence, SortsPairsByTheKeyBeforeAndTheUnpairedKeys) {
  const Correspondence c = sample();
  ASSERT_EQ(c.pairs().size(), 3u);
  EXPECT_EQ(c.pairs()[0].before, "a");
  EXPECT_EQ(c.pairs()[1].before, "b");
  EXPECT_EQ(c.pairs()[2].before, "c");
  EXPECT_EQ(c.unpairedBefore(), (std::vector<std::string>{"p", "q"}));
  EXPECT_EQ(c.unpairedAfter(), (std::vector<std::string>{"v", "w"}));
}

/// Each side's key finds its partner, and a key in no pair finds none (REQ-01470-1).
TEST(TestCorrespondence, FindsEachSidesPartnerAndNoneForAnUnpairedKey) {
  const Correspondence c = sample();
  EXPECT_EQ(c.afterOf("b"), std::optional<std::string_view>("y"));
  EXPECT_EQ(c.beforeOf("x"), std::optional<std::string_view>("c"));
  EXPECT_EQ(c.beforeOf("z"), std::optional<std::string_view>("a"));
  EXPECT_EQ(c.afterOf("p"), std::nullopt);
  EXPECT_EQ(c.beforeOf("v"), std::nullopt);
  EXPECT_EQ(c.afterOf("zz"), std::nullopt);
}

/// It counts the pairs that wait for a person (REQ-01470-1).
TEST(TestCorrespondence, CountsTheProposedPairs) {
  EXPECT_EQ(sample().proposed(), 1u);
  EXPECT_EQ(Correspondence({}, {}, {}).proposed(), 0u);
}

/// Written as one record: the pairs in order with what found each, then each side's unpaired keys, fields by name
/// (REQ-01470-1).
TEST(TestCorrespondence, WritesItselfAsOneDocument) {
  const auto sink = drift::core::emit::SinkFactory::json(false);
  Correspondence({Pair{"a", "z", 1, Rule::Key, "same key", false}}, {"p"}, {},
                 {Merge{{"n", "m"}, {"y"}, Rule::Lifted, "moved up", false}})
      .emit(*sink);
  EXPECT_EQ(sink->result(),
            R"({"merges":[{"after":["y"],"before":["m","n"],"evidence":"moved up","proposed":false,"rule":"lifted"}],)"
            R"("pairs":[{"after":"z","before":"a","evidence":"same key","level":1,"proposed":false,"rule":"key"}],)"
            R"("unpaired":{"after":[],"before":["p"]}})");
}

/// The merges come sorted by the key after, each one's keys before sorted, and none when the ladder made none
/// (REQ-01496-1).
TEST(TestCorrespondence, SortsTheMergesByTheKeyAfterAndEachOnesKeysBefore) {
  const Correspondence c({}, {}, {},
                         {Merge{{"q", "p"}, {"z"}, Rule::Lifted, "", false}, Merge{{"b", "a"}, {"y"}, Rule::Lifted, "", true}});
  ASSERT_EQ(c.merges().size(), 2u);
  EXPECT_EQ(c.merges()[0].after, std::vector<std::string>{"y"});
  EXPECT_EQ(c.merges()[0].before, (std::vector<std::string>{"a", "b"}));
  EXPECT_EQ(c.merges()[1].before, (std::vector<std::string>{"p", "q"}));
  EXPECT_TRUE(Correspondence({}, {}, {}).merges().empty());
}

/// A key before is followed to its pair's key after, or else to the one key after of the merge it is in; a key in no
/// pair and no merge, or in a merge into several keys, is followed nowhere (REQ-01480-2, DS-1077).
TEST(TestCorrespondence, FollowsAKeyThroughItsPairOrItsMerge) {
  const Correspondence c({Pair{"a", "x", 1}}, {"u"}, {},
                         {Merge{{"q", "p"}, {"z"}, Rule::Lifted, "", false}, Merge{{"m"}, {"s", "t"}, Rule::Lifted, "", false}});
  EXPECT_EQ(c.followed("a"), std::optional<std::string_view>("x"));
  EXPECT_EQ(c.followed("p"), std::optional<std::string_view>("z"));
  EXPECT_EQ(c.followed("q"), std::optional<std::string_view>("z"));
  EXPECT_EQ(c.followed("m"), std::nullopt);
  EXPECT_EQ(c.followed("u"), std::nullopt);
  EXPECT_EQ(c.afterOf("p"), std::nullopt);  // a merged key is in no pair
  const Correspondence copy = c;           // the index holds rows, not views: a copy follows on its own
  EXPECT_EQ(copy.followed("q"), std::optional<std::string_view>("z"));
}

}  // namespace
