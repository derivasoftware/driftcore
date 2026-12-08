#include "drift/core/parse/SyntaxNodes.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>

namespace drift {
namespace core {
namespace parse {

SyntaxNodes::SyntaxNodes(TSNode root) {
  TSTreeCursor cursor = ts_tree_cursor_new(root);
  std::size_t around = none, last = none;  // the node around the cursor's, and the sibling before it
  for (bool more = true; more;) {
    const std::size_t i = entries_.size();
    entries_.emplace_back();
    SyntaxEntry& e = entries_.back();
    e.node = ts_tree_cursor_current_node(&cursor);
    e.parent = around;
    e.before = last;
    const bool missing = ts_node_is_missing(e.node);
    e.error = std::string(ts_node_type(e.node)) == "ERROR";
    if (ts_node_is_named(e.node) && !e.error && !missing)
      e.lastWhole = i;
    else if (last != none)
      e.lastWhole = entries_[last].lastWhole;
    // an error tree-sitter does not flag is none that stops the text (recovery leaves such nodes inside a larger error)
    e.flagged = (around == none || entries_[around].flagged) && (ts_node_has_error(e.node) || missing);
    if (e.flagged && (e.error || missing)) {
      const std::uint32_t start = ts_node_start_byte(e.node), end = ts_node_end_byte(e.node);
      firstErrorEnd_ = std::min(firstErrorEnd_, start == end ? end + 1 : end);  // an empty one is before what follows it
    }
    if (around != none) entries_[around].children.push_back(i);
    if (ts_tree_cursor_goto_first_child(&cursor)) {
      around = i;
      last = none;
      continue;
    }
    last = i;
    while (!ts_tree_cursor_goto_next_sibling(&cursor)) {
      if (!ts_tree_cursor_goto_parent(&cursor)) {
        more = false;
        break;
      }
      last = around;
      around = entries_[around].parent;
    }
  }
  ts_tree_cursor_delete(&cursor);

  std::set<std::pair<std::string, std::string>> pairs;
  for (std::size_t i = 0; i < entries_.size(); ++i) {
    std::pair<std::string, std::string> own;
    entries_[i].box = delimiters(i, own);
    if (entries_[i].box && !entries_[i].error) pairs.insert(own);
  }
  int depth = 0;
  for (const SyntaxEntry& e : entries_) {
    if (!e.children.empty()) continue;
    const std::string type = ts_node_type(e.node);
    for (const auto& p : pairs) {
      if (type != p.first && type != p.second) continue;
      depth += type == p.first ? 1 : -1;
      depths_.push_back({ts_node_start_byte(e.node), depth});
      break;
    }
  }
}

// A box (DS-659): the last child is a token it ends at, and the first token before it that is no word and not the same
// (the "{" after a box's name) is the one it opens with.
bool SyntaxNodes::delimiters(std::size_t i, std::pair<std::string, std::string>& out) const {
  const std::vector<std::size_t>& inside = entries_[i].children;
  if (!ts_node_is_named(entries_[i].node) || inside.size() < 2) return false;
  const TSNode last = entries_[inside.back()].node;
  if (ts_node_is_named(last) || ts_node_is_missing(last)) return false;
  out.second = ts_node_type(last);
  for (std::size_t k = 0; k + 1 < inside.size(); ++k) {
    const TSNode c = entries_[inside[k]].node;
    if (ts_node_is_named(c)) continue;
    const std::string type = ts_node_type(c);
    if (type != out.second && !type.empty() && !std::isalpha(static_cast<unsigned char>(type[0]))) {
      out.first = type;
      return true;
    }
  }
  return false;
}

int SyntaxNodes::depthBefore(std::uint32_t at) const {
  const auto it = std::lower_bound(depths_.begin(), depths_.end(), at, [](const auto& d, std::uint32_t byte) { return d.first < byte; });
  return it == depths_.begin() ? 0 : std::prev(it)->second;
}

int SyntaxNodes::deepestBetween(std::uint32_t from, std::uint32_t to) const {
  int deepest = depthBefore(from);
  auto it = std::lower_bound(depths_.begin(), depths_.end(), from, [](const auto& d, std::uint32_t byte) { return d.first < byte; });
  for (; it != depths_.end() && it->first < to; ++it) deepest = std::max(deepest, it->second);
  return deepest;
}

std::size_t SyntaxNodes::lastBefore(std::size_t i, std::uint32_t at) const {
  const std::vector<std::size_t>& inside = entries_[i].children;
  const auto it = std::lower_bound(inside.begin(), inside.end(), at, [this](std::size_t c, std::uint32_t byte) {
    return ts_node_start_byte(entries_[c].node) < byte;
  });
  return it == inside.begin() ? none : entries_[*std::prev(it)].lastWhole;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
