#ifndef DRIFTSPEC_PARSE_LANGUAGE_HPP
#define DRIFTSPEC_PARSE_LANGUAGE_HPP

#include <string>
#include <vector>

#include "tree_sitter/api.h"

namespace ds {
namespace parse {

/// A language the core reads (driftcore): its tree-sitter grammar, the extension of its files and the names of its
/// grammar's fields, in the order of the language's own field enum. The core names no language; each hands it this.
struct Language {
  const TSLanguage* grammar = nullptr;
  std::string extension;            ///< with its dot: ".ds"
  std::vector<std::string> fields;  ///< the grammar's field names, at the place of each value of the language's enum
};

}  // namespace parse
}  // namespace ds

#endif  // DRIFTSPEC_PARSE_LANGUAGE_HPP
