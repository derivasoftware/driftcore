#include "drift/core/parse/SyntaxError.hpp"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Lookahead.hpp"

namespace drift {
namespace core {
namespace parse {

std::string SyntaxError::contextOf(TSNode node) const {
  for (TSNode n = ts_node_parent(node); !ts_node_is_null(n); n = ts_node_parent(n)) {
    const std::string type = ts_node_type(n);
    for (const auto& place : language_.places)
      if (type == place.first) return " " + place.second;
  }
  return language_.elsewhere.empty() ? "" : " " + language_.elsewhere;
}

std::string SyntaxError::expectedAt(TSNode node) const {
  const TSNode before = ts_node_prev_sibling(node);
  const TSStateId state = ts_node_is_null(before) ? ts_node_parse_state(node) : ts_node_next_parse_state(before);
  const Lookahead takes(*ts_node_language(node), state, Lookahead::symbolWordsOf(language_));
  if (takes.keywords().size() > 16) return "";  // recovery lost its place: the list would be the whole language, noise
  std::string out;
  for (const auto& w : takes.words()) out += (out.empty() ? "" : ", ") + w;
  return out;
}

bool SyntaxError::place(TSNode node, ParsedFile& file) const {
  const bool missing = ts_node_is_missing(node);
  const bool error = std::string(ts_node_type(node)) == "ERROR";
  if (error) {  // recovery may wrap a whole block: a narrower error inside it says more
    for (uint32_t i = 0; i < ts_node_child_count(node); ++i) {
      const TSNode child = ts_node_child(node, i);
      if (ts_node_has_error(child) && place(child, file)) return true;
    }
  }
  if (missing || error) {
    const TSPoint at = ts_node_start_point(node);
    file.errorLine = static_cast<int>(at.row) + 1;
    file.errorColumn = static_cast<int>(at.column) + 1;
    if (missing) {
      file.errorDetail = std::string("missing `") + ts_node_type(node) + "`" + contextOf(node);
      const std::string expected = expectedAt(node);  // the parser closed early: what was written there is not taken
      if (!expected.empty()) file.errorDetail += ", which takes " + expected;
    } else {
      std::string snippet = text_.substr(ts_node_start_byte(node), ts_node_end_byte(node) - ts_node_start_byte(node));
      snippet = snippet.substr(0, snippet.find('\n'));
      if (snippet.size() > 24) {  // cut on a code point boundary, never inside one: the message stays UTF-8 (DS-334)
        std::size_t cut = 24;
        while (cut > 0 && (static_cast<unsigned char>(snippet[cut]) & 0xC0) == 0x80) --cut;
        snippet = snippet.substr(0, cut) + "...";
      }
      file.errorDetail = "unexpected `" + snippet + "`" + contextOf(node);
      const std::string expected = expectedAt(node);
      if (!expected.empty()) file.errorDetail += "; it takes " + expected;
    }
    return true;
  }
  if (!ts_node_has_error(node)) return false;
  for (uint32_t i = 0; i < ts_node_child_count(node); ++i) {
    if (place(ts_node_child(node, i), file)) return true;
  }
  return false;
}

void SyntaxError::independent(TSNode node, std::vector<TSNode>& out) {
  if (ts_node_is_missing(node) || std::string(ts_node_type(node)) == "ERROR") {
    out.push_back(node);  // an error holds what follows it until recovery: a narrower one inside it is its own place
    return;
  }
  if (!ts_node_has_error(node)) return;
  for (uint32_t i = 0; i < ts_node_child_count(node); ++i) independent(ts_node_child(node, i), out);
}

std::vector<FileError> SyntaxError::every(TSNode node) const {
  std::vector<TSNode> nodes;
  independent(node, nodes);
  std::vector<FileError> out;
  for (const TSNode n : nodes) {
    ParsedFile placed;
    if (place(n, placed)) out.push_back({placed.errorLine, placed.errorColumn, placed.errorDetail});
  }
  return out;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
