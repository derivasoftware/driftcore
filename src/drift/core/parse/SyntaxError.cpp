#include "drift/core/parse/SyntaxError.hpp"

#include <cctype>
#include <cstdint>
#include <string>
#include <utility>
#include <set>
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

// The tokens a box opens and closes with, its own (DS-659): the last anonymous child it ends at, and the first anonymous
// child before it that is no word (the "{" after a box's name); none for a node that is no box.
bool SyntaxError::delimiters(TSNode node, std::string& opener, std::string& closer) {
  const uint32_t count = ts_node_child_count(node);
  if (!ts_node_is_named(node) || count < 2) return false;
  const TSNode last = ts_node_child(node, count - 1);
  if (ts_node_is_named(last) || ts_node_is_missing(last)) return false;
  closer = ts_node_type(last);
  for (uint32_t i = 0; i + 1 < count; ++i) {
    const TSNode c = ts_node_child(node, i);
    const std::string type = ts_node_type(c);
    if (!ts_node_is_named(c) && type != closer && !type.empty() && !std::isalpha(static_cast<unsigned char>(type[0]))) {
      opener = type;
      return true;
    }
  }
  return false;
}

// Every pair of tokens a box of the tree opens and closes with.
void SyntaxError::pairsUnder(TSNode node, std::set<std::pair<std::string, std::string>>& out) {
  std::string opener, closer;
  if (std::string(ts_node_type(node)) != "ERROR" && delimiters(node, opener, closer)) out.insert({opener, closer});
  for (uint32_t i = 0; i < ts_node_child_count(node); ++i) pairsUnder(ts_node_child(node, i), out);
}

// The boxes the text opened before `at`: each opening token of a pair less each closing one, over every token that ends
// before it, errors included (an error takes the "{" it was written with).
int SyntaxError::depthBefore(TSNode node, uint32_t at, const std::set<std::pair<std::string, std::string>>& pairs) {
  if (ts_node_start_byte(node) >= at) return 0;
  if (ts_node_child_count(node) == 0) {
    const std::string type = ts_node_type(node);
    for (const auto& p : pairs) {
      if (type == p.first) return 1;
      if (type == p.second) return -1;
    }
    return 0;
  }
  int out = 0;
  for (uint32_t i = 0; i < ts_node_child_count(node); ++i) out += depthBefore(ts_node_child(node, i), at, pairs);
  return out;
}

// After an earlier error, the box the text before `node` left it in (DS-659): from the root, the last box that starts
// before it at each level, as many levels down as the text opened; named by the deepest node the language has words
// for on the way. Null when the text opened none, or the tree has fewer boxes than that.
const std::string* SyntaxError::meantPlace(TSNode node) const {
  TSNode root = node;
  for (TSNode p = ts_node_parent(root); !ts_node_is_null(p); p = ts_node_parent(p)) root = p;
  std::set<std::pair<std::string, std::string>> pairs;
  pairsUnder(root, pairs);
  const uint32_t at = ts_node_start_byte(node);
  int depth = depthBefore(root, at, pairs);
  const std::string* words = nullptr;
  for (TSNode current = root; depth > 0;) {
    TSNode next = {};
    for (uint32_t i = 0; i < ts_node_named_child_count(current); ++i) {
      const TSNode c = ts_node_named_child(current, i);
      if (ts_node_start_byte(c) < at && std::string(ts_node_type(c)) != "ERROR" && !ts_node_is_missing(c)) next = c;
    }
    if (ts_node_is_null(next)) return nullptr;
    std::string opener, closer;
    if (delimiters(next, opener, closer)) --depth;
    if (const std::string* w = placeOf(next)) words = w;
    current = next;
  }
  return words;
}

// Whether an error stands before `node` in the text: what an earlier error left behind may have closed a box early.
bool SyntaxError::errorBefore(TSNode node) {
  TSNode root = node;
  for (TSNode p = ts_node_parent(root); !ts_node_is_null(p); p = ts_node_parent(p)) root = p;
  const uint32_t at = ts_node_start_byte(node);
  std::vector<TSNode> stack{root};
  while (!stack.empty()) {
    const TSNode n = stack.back();
    stack.pop_back();
    if (ts_node_start_byte(n) >= at || (!ts_node_has_error(n) && !ts_node_is_missing(n))) continue;
    if ((std::string(ts_node_type(n)) == "ERROR" || ts_node_is_missing(n)) && ts_node_end_byte(n) <= at) return true;
    for (uint32_t i = 0; i < ts_node_child_count(n); ++i) stack.push_back(ts_node_child(n, i));
  }
  return false;
}

std::string SyntaxError::contextOf(TSNode node) const {
  if (errorBefore(node))
    if (const std::string* meant = meantPlace(node)) return " " + *meant;  // after an earlier error (DS-659)
  for (TSNode n = ts_node_parent(node); !ts_node_is_null(n); n = ts_node_parent(n))
    if (const std::string* words = placeOf(n)) return " " + *words;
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
