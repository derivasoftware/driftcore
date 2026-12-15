#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/CompiledBody.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"

namespace {

using drift::core::rules::CompiledBody;

/// A body as the search reads it (REQ-01662-1): per literal, its terms' slots and constants, and what it reads by
/// index, each kept beside the body and the owner it was compiled for.
TEST(TestCompiledBody, ABodyKeepsPerLiteralWhatTheSearchLooksUpOnce) {
  const std::string d = "p@m::d";
  CompiledBody c;
  c.owner = "p@m::r";
  c.body.resize(2);
  c.body[0].form = drift::core::rules::LiteralForm::Relation;
  c.body[1].form = drift::core::rules::LiteralForm::Call;
  c.slots = {{0, 1}, {1}};
  c.constants = {{nullptr, nullptr}, {nullptr}};
  c.calls = {nullptr, &d};
  c.extensions = {nullptr, nullptr};
  c.relations = {3, -1};
  c.kinds = {-1, -1};
  c.patterns = {nullptr, nullptr};
  EXPECT_EQ(c.slots.size(), c.body.size());
  EXPECT_EQ(*c.calls[1], "p@m::d");
  EXPECT_EQ(c.relations[0], 3);
  EXPECT_EQ(c.extensions[1], nullptr);  // looked up when first solved, never before
}

}  // namespace
