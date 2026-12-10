#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/HandedFiles.hpp"

namespace {

using drift::core::workspace::HandedFiles;
using Paths = std::vector<std::string>;

/// Handed files come out as name:relative in path order whatever order they were handed in, hidden ones and other
/// extensions not read; each is read back as handed, and one never handed is refused (REQ-01403-1).
TEST(TestHandedFiles, YieldsItsFilesInPathOrderAndReadsEachAsHanded) {
  const HandedFiles spec("spec", {{"z.ds", "z"}, {"sub/b.ds", "b"}, {"a.ds", "a"}, {".git/x.ds", "h"}, {"sub/.d.ds", "h"}, {"n.txt", "n"}});
  EXPECT_EQ(spec.files(".ds"), (Paths{"spec:a.ds", "spec:sub/b.ds", "spec:z.ds"}));
  EXPECT_EQ(spec.files(".txt"), (Paths{"spec:n.txt"}));
  EXPECT_EQ(spec.text("spec:sub/b.ds"), "b");
  EXPECT_EQ(spec.text("spec:z.ds"), "z");
  EXPECT_THROW(spec.text("spec:gone.ds"), std::invalid_argument);
  EXPECT_EQ(spec.relative("spec:sub/b.ds"), "sub/b.ds");
  EXPECT_FALSE(spec.folder().has_value());
}

/// A handed root claims the paths written with its name and a colon, above any folder, and no other (REQ-01403-1).
TEST(TestHandedFiles, ClaimsOnlyThePathsWrittenWithItsName) {
  const HandedFiles spec("spec", {{"a.ds", "a"}});
  EXPECT_EQ(spec.depth("spec:a.ds"), std::optional<std::size_t>(std::numeric_limits<std::size_t>::max()));
  EXPECT_FALSE(spec.depth("specs:a.ds").has_value());
  EXPECT_FALSE(spec.depth("spe:a.ds").has_value());
  EXPECT_FALSE(spec.depth("spec").has_value());
  EXPECT_FALSE(spec.depth("/x/spec/a.ds").has_value());
}

/// A path that is not relative and inside the root, and two files at one path, are refused (REQ-01403-1).
TEST(TestHandedFiles, RefusesAPathOutsideTheRootAndTwoFilesAtOnePath) {
  for (const std::string bad : {"", "/abs.ds", "../up.ds", "a/../b.ds", "./a.ds", "a//b.ds", "a/", "a\\b.ds"})
    EXPECT_THROW(HandedFiles("spec", {{bad, "x"}}), std::invalid_argument) << bad;
  EXPECT_THROW(HandedFiles("spec", {{"a.ds", "1"}, {"b.ds", "2"}, {"a.ds", "3"}}), std::invalid_argument);
  EXPECT_NO_THROW(HandedFiles("spec", {}));
}

}  // namespace
