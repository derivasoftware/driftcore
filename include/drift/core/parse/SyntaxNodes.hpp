#ifndef DRIFTCORE_PARSE_SYNTAXNODES_HPP
#define DRIFTCORE_PARSE_SYNTAXNODES_HPP

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace parse {

/// One node of SyntaxNodes: what tree-sitter would count again to say. A place in no node is SyntaxNodes::none.
struct SyntaxEntry {
  TSNode node = {};
  std::size_t parent = static_cast<std::size_t>(-1);
  std::size_t before = static_cast<std::size_t>(-1);
  std::vector<std::size_t> children;
  std::size_t lastWhole = static_cast<std::size_t>(-1);  ///< itself or the nearest sibling before it that is named, no error and not invented
  bool error = false;
  bool flagged = false;  ///< tree-sitter says it, and every node around it, holds an error
  bool box = false;
};

/// The nodes of one tree in document order, read in one walk (DS-813): tree-sitter finds a node's parent, its sibling or
/// its nth child by counting from the first each time, so asking it once per error costs the whole file per error.
/// What describes an error asks this instead. Everything here is found once, for the file.
class SyntaxNodes {
 public:
  /// A place in no node.
  static constexpr std::size_t none = static_cast<std::size_t>(-1);

  /// Reads the tree under `root`; its nodes are valid while the tree is.
  explicit SyntaxNodes(TSNode root);

  /// The node at `i`; the root is 0.
  TSNode node(std::size_t i) const { return entries_[i].node; }
  /// The node around `i`; none for the root.
  std::size_t parent(std::size_t i) const { return entries_[i].parent; }
  /// The sibling before `i`; none for a first child.
  std::size_t before(std::size_t i) const { return entries_[i].before; }
  /// The children of `i`, in order.
  const std::vector<std::size_t>& children(std::size_t i) const { return entries_[i].children; }
  bool isError(std::size_t i) const { return entries_[i].error; }
  /// Whether an error ends before byte `at`, where a node starts.
  bool errorBefore(std::uint32_t at) const { return firstErrorEnd_ <= at; }
  /// The boxes the text opened before byte `at`: each opening token of a box's pair less each closing one.
  int depthBefore(std::uint32_t at) const;
  /// The most boxes the text holds open at any token from byte `from` to before byte `to` (DS-986).
  int deepestBetween(std::uint32_t from, std::uint32_t to) const;
  /// The last named child of `i` that starts before byte `at`, errors and invented tokens apart; none when there is none.
  std::size_t lastBefore(std::size_t i, std::uint32_t at) const;
  /// Whether `i` is a box: it opens and closes with a token of its own.
  bool isBox(std::size_t i) const { return entries_[i].box; }

 private:
  /// The tokens the node at `i` opens and closes with when it is a box; false when it is none.
  bool delimiters(std::size_t i, std::pair<std::string, std::string>& out) const;

  std::vector<SyntaxEntry> entries_;
  std::uint32_t firstErrorEnd_ = static_cast<std::uint32_t>(-1);
  std::vector<std::pair<std::uint32_t, int>> depths_;  ///< each delimiter's first byte, and the depth it leaves
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_SYNTAXNODES_HPP
