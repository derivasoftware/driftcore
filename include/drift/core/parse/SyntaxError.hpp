#ifndef DRIFTCORE_PARSE_SYNTAXERROR_HPP
#define DRIFTCORE_PARSE_SYNTAXERROR_HPP

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Language.hpp"
#include "drift/core/parse/Parser.hpp"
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

  /// Writes into `file` the place of the first error under `node` and what is wrong there; false when there is none.
  bool place(TSNode node, ParsedFile& file) const;
  /// Every error under `node` that no other error holds, each placed as place() places it, in the order of the text
  /// (DS-653).
  std::vector<FileError> every(TSNode node) const;

 private:
  /// Where an error sits, with a space before it: the language's words for the nearest node around it it names.
  std::string contextOf(TSNode node) const;
  /// The language's words for a node of `node`'s type; null when its table names none.
  const std::string* placeOf(TSNode node) const;
  /// After an earlier error, the words of the box the text before `node` left it in (DS-659); null when none.
  const std::string* meantPlace(TSNode node) const;
  /// Whether an error ends before `node` starts.
  static bool errorBefore(TSNode node);
  /// The tokens `node` opens and closes with when it is a box; false when it is none.
  static bool delimiters(TSNode node, std::string& opener, std::string& closer);
  /// Every pair of tokens a box under `node` opens and closes with.
  static void pairsUnder(TSNode node, std::set<std::pair<std::string, std::string>>& out);
  /// The opening tokens less the closing ones under `node` that start before byte `at`.
  static int depthBefore(TSNode node, uint32_t at, const std::set<std::pair<std::string, std::string>>& pairs);
  /// Gathers under `node` each ERROR or MISSING node no other ERROR holds, in the order of the text.
  static void independent(TSNode node, std::vector<TSNode>& out);
  /// What the grammar would have taken where the error starts, in its language's words, joined; "" when recovery lost
  /// its place.
  std::string expectedAt(TSNode node) const;

  const std::string& text_;
  const Language& language_;
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_SYNTAXERROR_HPP
