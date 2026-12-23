#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "drift/core/emit/Sink.hpp"
#include "drift/core/emit/SinkFactory.hpp"

namespace {

/// REQ-00843-1, through the door a consumer uses: the JSON sink SinkFactory hands out, which is unchecked in a
/// Release build, still refuses every write that would make its document no JSON, and takes a right one.
// @verifies VER-00843-1
TEST(TestSinkRefusesBrokenJson, TheSinkTheFactoryHandsOutRefusesAWriteThatBreaksTheJsonInEveryBuild) {
  const auto refused = [](void (*write)(drift::core::emit::ISink&)) {
    for (const bool pretty : {false, true}) {
      const std::unique_ptr<drift::core::emit::ISink> sink = drift::core::emit::SinkFactory::json(pretty);
      try {
        write(*sink);
        (void)sink->result();
      } catch (const std::logic_error&) {
        continue;
      }
      return false;
    }
    return true;
  };
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.beginList().field("a"); }));               // a field in a list
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.beginRecord().value("a"); }));             // a value with no field
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.beginRecord().field("a").endRecord(); })); // a field with no value
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.beginRecord().endList(); }));              // a record closed as a list
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.beginList(); }));                          // a result taken while open
  EXPECT_TRUE(refused([](drift::core::emit::ISink& s) { s.null().null(); }));                        // two documents
  EXPECT_FALSE(refused([](drift::core::emit::ISink& s) { s.beginRecord().field("a").value("b").endRecord(); }));
}

}  // namespace
