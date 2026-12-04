#ifndef DRIFTCORE_PARSE_TREEREADER_HPP
#define DRIFTCORE_PARSE_TREEREADER_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "drift/core/parse/Parser.hpp"
#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace parse {

/// Where a node is written in its file: lines and columns from 1, its end included. The file is the reader's.
struct Span {
  int line = 0;
  int column = 0;
  int endLine = 0;
  int endColumn = 0;
};

/// The syntax tree of one parsed file, read (DS-354): what a node is, its fields and their text, where it is written.
/// What binds the model asks this; nothing here knows the model. The fields are read by the ids of the grammar the
/// file was parsed with, which its tree carries (DS-374).
class TreeReader {
 public:
  /// A reader of `file`, which it does not keep beyond itself; each field the file's language names is resolved to its id
  /// once, and a field the grammar lacks throws std::logic_error.
  explicit TreeReader(const ParsedFile& file) : file_(file), ids_(resolve(language(), file.language->fields)) {}
  // a temporary file is refused: the reader keeps a reference to it (DS-864)
  explicit TreeReader(const ParsedFile&& file) = delete;

  /// Whether `node` is of the grammar's `type`.
  static bool is(TSNode node, const char* type) { return std::strcmp(ts_node_type(node), type) == 0; }
  /// The child of `node` in `field`; a null node when there is none. The field is read by its id (DS-360).
  template <class Field>
  TSNode child(TSNode node, Field field) const {
    return ts_node_child_by_field_id(node, idOf(static_cast<std::size_t>(field)));
  }
  /// Every child in `field` (a field may repeat: bases, modifiers).
  template <class Field>
  std::vector<TSNode> childrenNamed(TSNode node, Field field) const {
    return childrenAt(node, idOf(static_cast<std::size_t>(field)));
  }

  /// The text of the child in `field`; "" when there is none.
  template <class Field>
  std::string fieldText(TSNode node, Field field) const {
    const TSNode c = child(node, field);
    return ts_node_is_null(c) ? std::string() : textOf(c);
  }
  /// The text a node spans.
  std::string textOf(TSNode node) const {
    const uint32_t start = ts_node_start_byte(node);
    return file_.text.substr(start, ts_node_end_byte(node) - start);
  }
  /// Where a node is written in the file.
  static Span spanOf(TSNode node) {
    const TSPoint start = ts_node_start_point(node);
    const TSPoint end = ts_node_end_point(node);
    return {static_cast<int>(start.row) + 1, static_cast<int>(start.column) + 1, static_cast<int>(end.row) + 1,
            static_cast<int>(end.column) + 1};
  }
  /// The tree's root.
  TSNode root() const;
  const ParsedFile& file() const { return file_; }
  /// The grammar the file was parsed with, as its tree carries it.
  const TSLanguage& language() const { return *ts_tree_language(file_.tree.get()); }

 private:
  /// The grammar's id of `field`, from the table resolved with the reader.
  TSFieldId idOf(std::size_t field) const { return ids_[field]; }
  std::vector<TSNode> childrenAt(TSNode node, TSFieldId id) const;
  /// Each field's id in `language`, by its place in the language's field names (driftcore), looked up by its name.
  static std::vector<TSFieldId> resolve(const TSLanguage& language, const std::vector<std::string>& names);

  const ParsedFile& file_;
  const std::vector<TSFieldId> ids_;
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_TREEREADER_HPP
