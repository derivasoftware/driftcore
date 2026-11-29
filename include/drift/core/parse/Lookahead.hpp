#ifndef DRIFTCORE_PARSE_LOOKAHEAD_HPP
#define DRIFTCORE_PARSE_LOOKAHEAD_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Language.hpp"
#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace parse {

/// What the grammar takes in one parse state (DS-84, DS-374): its keywords, and the words its language hands for the
/// symbols the state takes (DS-652). What a syntax error says the grammar takes and what an editor completes with read
/// it here.
class Lookahead {
 public:
  /// Reads the state `state` of `grammar`; `symbolWords` are the language's words for its symbols, in their order. A
  /// state the grammar cannot iterate takes nothing.
  Lookahead(const TSLanguage& grammar, TSStateId state, const std::vector<std::pair<std::string, std::string>>& symbolWords);

  /// The keywords it takes, each once, in alphabetical order.
  const std::vector<std::string>& keywords() const { return keywords_; }
  /// The keywords, then the language's word for each of its symbols the state takes, each once, in the language's order.
  std::vector<std::string> words() const;

  /// The words `language` hands for its symbols; for a language that hands none, the two DriftSpec's grammar was read
  /// with before languages handed them, "@" as "@annotation" and "name" as "key: value" (transitional, DS-652).
  static const std::vector<std::pair<std::string, std::string>>& symbolWordsOf(const Language& language);

 private:
  std::vector<std::string> keywords_;
  std::vector<std::string> symbols_;  ///< the words of the language's symbols the state takes, in the language's order
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_LOOKAHEAD_HPP
