// @verifies VER-00784-1
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>

#include "drift/core/parse/Parser.hpp"

namespace {

using drift::core::parse::Language;
using drift::core::parse::Parser;

/// A parser is refused where it is made when it could read nothing (REQ-00784-1).
class TestRefusedGrammar : public ::testing::Test {};

TEST_F(TestRefusedGrammar, ALanguageWithNoGrammarIsRefused) {
  EXPECT_THROW(Parser{std::make_shared<const Language>()}, std::invalid_argument);
  EXPECT_THROW(Parser{std::shared_ptr<const Language>()}, std::invalid_argument);
}

TEST_F(TestRefusedGrammar, AGrammarOfAnotherVersionIsRefused) {
  alignas(std::max_align_t) static const std::uint32_t old[256] = {1};  // a grammar starts with its version: 1 is too old
  auto language = std::make_shared<Language>();
  language->grammar = reinterpret_cast<const TSLanguage*>(old);
  EXPECT_THROW(Parser{language}, std::invalid_argument);
}

}  // namespace
