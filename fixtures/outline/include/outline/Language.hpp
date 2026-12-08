#ifndef OUTLINE_LANGUAGE_HPP
#define OUTLINE_LANGUAGE_HPP

#include <memory>

#include "drift/core/parse/Language.hpp"

namespace outline {

/// outline, the second language of driftcore's tests (DS-986): a slice of driftspec's grammar whose recovery wraps
/// two misspelt openers in one error. Its grammar, ".ol", its field names and where a syntax error sits in its words.
std::shared_ptr<const drift::core::parse::Language> language();

}  // namespace outline

#endif  // OUTLINE_LANGUAGE_HPP
