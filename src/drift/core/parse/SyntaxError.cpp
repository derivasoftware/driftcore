#include "drift/core/parse/SyntaxError.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include "drift/core/parse/Lookahead.hpp"

namespace drift {
namespace core {
namespace parse {

const std::string* SyntaxError::placeOf(TSNode node) const {
  const std::string type = ts_node_type(node);
  for (const auto& place : language_.places)
    if (type == place.first) return &place.second;
  return nullptr;
}

// After an earlier error, the box the text before `i` left it in (DS-659): from the root, the last box that starts
// before it at each level, as many levels down as the text opened; named by the deepest node the language has words
// for on the way. Null when the text opened none, or the tree has fewer boxes than that.
const std::string* SyntaxError::meantPlace(const SyntaxNodes& nodes, std::size_t i) const {
  const uint32_t at = ts_node_start_byte(nodes.node(i));
  int depth = nodes.depthBefore(at);
  const std::string* words = nullptr;
  for (std::size_t current = 0; depth > 0;) {
    current = nodes.lastBefore(current, at);
    if (current == SyntaxNodes::none) return nullptr;
    if (nodes.isBox(current)) --depth;
    if (const std::string* w = placeOf(nodes.node(current))) words = w;
  }
  return words;
}

std::string SyntaxError::contextOf(const SyntaxNodes& nodes, std::size_t i) const {
  if (nodes.errorBefore(ts_node_start_byte(nodes.node(i))))
    if (const std::string* meant = meantPlace(nodes, i)) return " " + *meant;  // after an earlier error (DS-659)
  for (std::size_t n = nodes.parent(i); n != SyntaxNodes::none; n = nodes.parent(n))
    if (const std::string* words = placeOf(nodes.node(n))) return " " + *words;
  return language_.elsewhere.empty() ? "" : " " + language_.elsewhere;
}

std::string SyntaxError::expectedAt(const SyntaxNodes& nodes, std::size_t i) const {
  const TSNode node = nodes.node(i);
  const std::size_t before = nodes.before(i);
  const TSStateId state = before == SyntaxNodes::none ? ts_node_parse_state(node) : ts_node_next_parse_state(nodes.node(before));
  const Lookahead takes(*ts_node_language(node), state, Lookahead::symbolWordsOf(language_));
  if (takes.keywords().size() > 16) return "";  // recovery lost its place: the list would be the whole language, noise
  std::string out;
  for (const auto& w : takes.words()) out += (out.empty() ? "" : ", ") + w;
  return out;
}

bool SyntaxError::place(TSNode node, ParsedFile& file) const { return placeAt(SyntaxNodes(node), 0, file); }

bool SyntaxError::placeAt(const SyntaxNodes& nodes, std::size_t i, ParsedFile& file) const {
  const TSNode node = nodes.node(i);
  const bool missing = ts_node_is_missing(node);
  const bool error = nodes.isError(i);
  if (error) {  // recovery may wrap a whole block: a narrower error inside it says more
    for (const std::size_t child : nodes.children(i))
      if (ts_node_has_error(nodes.node(child)) && placeAt(nodes, child, file)) return true;
  }
  if (missing || error) {
    const TSPoint at = ts_node_start_point(node);
    file.errorLine = static_cast<int>(at.row) + 1;
    file.errorColumn = static_cast<int>(at.column) + 1;
    if (missing) {
      file.errorDetail = std::string("missing `") + ts_node_type(node) + "`" + contextOf(nodes, i);
      const std::string expected = expectedAt(nodes, i);  // the parser closed early: what was written there is not taken
      if (!expected.empty()) file.errorDetail += ", which takes " + expected;
    } else {
      std::string snippet = text_.substr(ts_node_start_byte(node), ts_node_end_byte(node) - ts_node_start_byte(node));
      snippet = snippet.substr(0, snippet.find('\n'));
      if (snippet.size() > 24) {  // cut on a code point boundary, never inside one: the message stays UTF-8 (DS-334)
        std::size_t cut = 24;
        while (cut > 0 && (static_cast<unsigned char>(snippet[cut]) & 0xC0) == 0x80) --cut;
        snippet = snippet.substr(0, cut) + "...";
      }
      file.errorDetail = "unexpected `" + snippet + "`" + contextOf(nodes, i);
      const std::string expected = expectedAt(nodes, i);
      if (!expected.empty()) file.errorDetail += "; it takes " + expected;
    }
    return true;
  }
  if (!ts_node_has_error(node)) return false;
  for (const std::size_t child : nodes.children(i))
    if (placeAt(nodes, child, file)) return true;
  return false;
}

std::vector<FileError> SyntaxError::every(TSNode node) const {
  const SyntaxNodes nodes(node);
  std::vector<FileError> out;
  std::vector<std::size_t> left{0};
  while (!left.empty()) {
    const std::size_t i = left.back();
    left.pop_back();
    if (ts_node_is_missing(nodes.node(i)) || nodes.isError(i)) {  // an error holds what follows it until recovery: a
      ParsedFile placed;                                          // narrower one inside it is its own place
      if (placeAt(nodes, i, placed)) out.push_back({placed.errorLine, placed.errorColumn, placed.errorDetail});
    } else if (ts_node_has_error(nodes.node(i))) {
      left.insert(left.end(), nodes.children(i).rbegin(), nodes.children(i).rend());
    }
  }
  return out;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
