#ifndef DRIFTCORE_PARSE_SYNTAXERROR_HPP
#define DRIFTCORE_PARSE_SYNTAXERROR_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "drift/core/parse/Language.hpp"
#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/SyntaxNodes.hpp"
#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace parse {

/// The first place a tree does not parse (REQ-00080-1, DS-374): an ERROR node, text the grammar did not expect, or a
/// MISSING one, a token it had to invent, found in document order; where it sits, in the words of the language it was
/// read in (DS-523), and what the grammar takes there.
class SyntaxError {
 public:
  /// Describes the errors of a tree parsed from `text` in `language`, both read and not kept beyond itself.
  SyntaxError(const std::string& text, const Language& language) : text_(text), language_(language) {}

  /// Writes into `file` the place of the first error under `node`, the root of what is read, and what is wrong there; false when there is none.
  bool place(TSNode node, ParsedFile& file) const;
  /// Every error under `node` that no other error holds, each placed as place() places it, in the order of the text
  /// (DS-653).
  std::vector<FileError> every(TSNode node) const;

 private:
  /// place() for the node at `start`: the first error under it, found at any depth.
  bool placeAt(const SyntaxNodes& nodes, std::size_t start, ParsedFile& file) const;
  /// The line (0-based) the first error inside the error at `i` starts on, the one the walk would meet first; -1 when
  /// it holds none (DS-978).
  static long innerErrorRow(const SyntaxNodes& nodes, std::size_t i);
  /// Where the error or missing token at `i` sits, and what it is, written into `file`.
  void describe(const SyntaxNodes& nodes, std::size_t i, ParsedFile& file) const;
  /// Where an error sits, with a space before it: the language's words for the nearest node around it it names.
  std::string contextOf(const SyntaxNodes& nodes, std::size_t i) const;
  /// The language's words for a node of `node`'s type; null when its table names none.
  const std::string* placeOf(TSNode node) const;
  /// After an earlier error, the words of the box the text before `i` left it in (DS-659); null when none.
  const std::string* meantPlace(const SyntaxNodes& nodes, std::size_t i) const;
  /// What the grammar would have taken where the error starts, in its language's words, joined; "" when recovery lost
  /// its place.
  std::string expectedAt(const SyntaxNodes& nodes, std::size_t i) const;

  const std::string& text_;
  const Language& language_;
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_SYNTAXERROR_HPP
