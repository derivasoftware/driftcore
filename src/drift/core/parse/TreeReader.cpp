#include "drift/core/parse/TreeReader.hpp"

#include <cstring>
#include <stdexcept>
#include <string>

namespace drift {
namespace core {
namespace parse {

std::vector<TSFieldId> TreeReader::resolve(const TSLanguage& language, const std::vector<std::string>& names) {
  std::vector<TSFieldId> out;
  out.reserve(names.size());
  for (std::size_t i = 0; i < names.size(); ++i) {
    const char* name = names[i].c_str();
    // the grammar numbers its fields in the order of the language's names from 1, so the id is confirmed by its name, one comparison;
    // a grammar numbered otherwise is looked up by name. Every file resolves its own table: this keeps it cheap (DS-374)
    const auto guess = static_cast<TSFieldId>(i + 1);
    const char* at = ts_language_field_name_for_id(&language, guess);
    const TSFieldId id =
        at && std::strcmp(at, name) == 0 ? guess : ts_language_field_id_for_name(&language, name, static_cast<uint32_t>(std::strlen(name)));
    if (id == 0) throw std::logic_error(std::string("the grammar has no field ") + name);
    out.push_back(id);
  }
  return out;
}

std::vector<TSNode> TreeReader::childrenAt(TSNode node, TSFieldId id) const {
  std::vector<TSNode> out;
  TSTreeCursor cursor = ts_tree_cursor_new(node);
  if (ts_tree_cursor_goto_first_child(&cursor)) {
    do {
      if (ts_tree_cursor_current_field_id(&cursor) == id) out.push_back(ts_tree_cursor_current_node(&cursor));
    } while (ts_tree_cursor_goto_next_sibling(&cursor));
  }
  ts_tree_cursor_delete(&cursor);
  return out;
}

TSNode TreeReader::root() const { return ts_tree_root_node(file_.tree.get()); }

}  // namespace parse
}  // namespace core
}  // namespace drift
