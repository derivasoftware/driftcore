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

// The first error under `start`, in the order a walk down the tree meets them, with a narrower error inside an error
// found before it (recovery may wrap a whole block). The walk keeps its own list of nodes still to look at, so a file
// nested any number of levels deep is searched on any stack (DS-830): it called itself once per level.
bool SyntaxError::placeAt(const SyntaxNodes& nodes, std::size_t start, ParsedFile& file) const {
  struct Step {
    std::size_t node;
    bool describe;  ///< an error whose children placed nothing: it is the place
  };
  std::vector<Step> left{{start, false}};
  while (!left.empty()) {
    const Step step = left.back();
    left.pop_back();
    if (step.describe) {
      describe(nodes, step.node, file);
      return true;
    }
    const std::size_t i = step.node;
    const TSNode node = nodes.node(i);
    const std::vector<std::size_t>& children = nodes.children(i);
    if (nodes.isError(i)) {  // its children with an error first, in order; then the error itself
      // unless the error starts on a line before its first inner one: recovery wrapped what followed the mistake in
      // it, and the mistake is where it starts (DS-978)
      const long inner = innerErrorRow(nodes, i);
      if (inner > static_cast<long>(ts_node_start_point(node).row)) {
        describe(nodes, i, file);
        return true;
      }
      left.push_back({i, true});
      for (auto c = children.rbegin(); c != children.rend(); ++c)
        if (ts_node_has_error(nodes.node(*c))) left.push_back({*c, false});
    } else if (ts_node_is_missing(node)) {
      describe(nodes, i, file);
      return true;
    } else if (ts_node_has_error(node)) {
      for (auto c = children.rbegin(); c != children.rend(); ++c) left.push_back({*c, false});
    }
  }
  return false;
}

// Down the first child that holds an error, as placeAt's walk goes, to the first error or invented token under `i`.
long SyntaxError::innerErrorRow(const SyntaxNodes& nodes, std::size_t i) {
  for (std::size_t n = i;;) {
    std::size_t next = SyntaxNodes::none;
    for (const std::size_t c : nodes.children(n))
      if (ts_node_has_error(nodes.node(c)) || ts_node_is_missing(nodes.node(c))) {
        next = c;
        break;
      }
    if (next == SyntaxNodes::none) return -1;
    if (nodes.isError(next) || ts_node_is_missing(nodes.node(next))) return static_cast<long>(ts_node_start_point(nodes.node(next)).row);
    n = next;
  }
}

// Where the error or the missing token at `i` sits, and what it is, in the language's words.
void SyntaxError::describe(const SyntaxNodes& nodes, std::size_t i, ParsedFile& file) const {
  const TSNode node = nodes.node(i);
  const bool missing = ts_node_is_missing(node);
  // after an earlier error the place is the box the text left it in, a guess; what the parser's state takes there is
  // another place's, so the list would contradict it (DS-854, LANG-04)
  const bool guessed = nodes.errorBefore(ts_node_start_byte(node)) && meantPlace(nodes, i) != nullptr;
  const TSPoint at = ts_node_start_point(node);
  file.errorLine = static_cast<int>(at.row) + 1;
  file.errorColumn = static_cast<int>(at.column) + 1;
  if (missing) {
    file.errorDetail = std::string("missing `") + ts_node_type(node) + "`" + contextOf(nodes, i);
    const std::string expected = guessed ? "" : expectedAt(nodes, i);  // the parser closed early: what was written there is not taken
    if (!expected.empty()) file.errorDetail += ", which takes " + expected;
  } else {
    file.errorDetail = "unexpected `" + snippetFrom(ts_node_start_byte(node), ts_node_end_byte(node)) + "`" + contextOf(nodes, i);
    const std::string expected = guessed ? "" : expectedAt(nodes, i);
    if (!expected.empty()) file.errorDetail += "; it takes " + expected;
  }
}

std::string SyntaxError::snippetFrom(std::uint32_t start, std::uint32_t end) const {
  std::string snippet = text_.substr(start, end - start);
  snippet = snippet.substr(0, snippet.find('\n'));
  if (snippet.size() > 24) {  // cut on a code point boundary, never inside one: the message stays UTF-8 (DS-334)
    std::size_t cut = 24;
    while (cut > 0 && (static_cast<unsigned char>(snippet[cut]) & 0xC0) == 0x80) --cut;
    snippet = snippet.substr(0, cut) + "...";
  }
  return snippet;
}

// Recovery may take a second misspelt opener into the error of the first (driftspec's 'clas A { } clas B { }'): a
// child that begins a line at the error's column, once the boxes the error opened have closed again, is where a
// declaration started over. A line still inside the first box, or after one never closed, is not (DS-986).
std::vector<std::size_t> SyntaxError::restartsIn(const SyntaxNodes& nodes, std::size_t i) const {
  std::vector<std::size_t> out;
  const TSNode error = nodes.node(i);
  const TSPoint at = ts_node_start_point(error);
  const std::uint32_t from = ts_node_start_byte(error);
  const int depth = nodes.depthBefore(from);
  // the deepest the text went since the last place said (the error's start, then each restart), carried forward from
  // one candidate to the next: each stretch of text is scanned once, the cost stays in proportion to the error's size
  std::uint32_t scanned = from;
  int deepest = depth;
  for (const std::size_t c : nodes.children(i)) {
    const TSNode child = nodes.node(c);
    if (!ts_node_is_named(child) || nodes.isError(c)) continue;
    const TSPoint p = ts_node_start_point(child);
    const std::uint32_t start = ts_node_start_byte(child);
    if (p.row <= at.row || p.column != at.column) continue;
    if (text_.find_first_not_of(" \t", start - p.column) != start) continue;  // not the first word of its line
    deepest = std::max(deepest, nodes.deepestBetween(scanned, start));
    scanned = start;
    if (nodes.depthBefore(start) != depth || deepest <= depth) continue;
    out.push_back(c);
    deepest = depth;
  }
  return out;
}

FileError SyntaxError::restartAt(const SyntaxNodes& nodes, std::size_t i) const {
  const TSNode node = nodes.node(i);
  const TSPoint at = ts_node_start_point(node);
  const std::uint32_t start = ts_node_start_byte(node);
  const std::size_t eol = text_.find('\n', start);
  const std::uint32_t end = static_cast<std::uint32_t>(eol == std::string::npos ? text_.size() : eol);
  return {static_cast<int>(at.row) + 1, static_cast<int>(at.column) + 1,
          "unexpected `" + snippetFrom(start, end) + "`" + contextOf(nodes, i)};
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
      if (!placeAt(nodes, i, placed)) continue;
      out.push_back({placed.errorLine, placed.errorColumn, placed.errorDetail});
      if (nodes.isError(i))
        for (const std::size_t r : restartsIn(nodes, i)) out.push_back(restartAt(nodes, r));  // DS-986
    } else if (ts_node_has_error(nodes.node(i))) {
      left.insert(left.end(), nodes.children(i).rbegin(), nodes.children(i).rend());
    }
  }
  return out;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
