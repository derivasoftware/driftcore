#ifndef DRIFTCORE_PARSE_LANGUAGE_HPP
#define DRIFTCORE_PARSE_LANGUAGE_HPP

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace parse {

/// A language the core reads (driftcore): its tree-sitter grammar, the extension of its files, the names of its
/// grammar's fields, in the order of the language's own field enum, the words a syntax error says where it sits
/// in, and the words a place that takes one of its symbols is completed with. The core names no language; each hands
/// it this.
struct Language {
  const TSLanguage* grammar = nullptr;
  std::string extension;            ///< with its dot: ".ds"
  std::vector<std::string> fields;  ///< the grammar's field names, at the place of each value of the language's enum
  /// A grammar node's type, to where an error inside it sits in the reader's words: {"class_body", "in a class"}.
  /// The nearest ancestor of the error the table names gives the words (DS-523).
  std::vector<std::pair<std::string, std::string>> places;
  std::string elsewhere;  ///< where an error sits when no ancestor is in `places`: "at the top of the file"; "" says nothing
  /// A symbol of the grammar, to the word a completion and a syntax error say for it when a place takes it, after the
  /// keywords and in this order: {"@", "@annotation"}, {"name", "key: value"} (DS-652). Unset, the core says the two
  /// words DriftSpec's grammar was read with before languages handed them; that fallback is transitional and goes
  /// once every language hands its own (an empty table then says none).
  std::optional<std::vector<std::pair<std::string, std::string>>> symbolWords;
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_LANGUAGE_HPP
