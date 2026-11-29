#include "sketch/Language.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

extern "C" const TSLanguage* tree_sitter_sketch(void);

namespace sketch {

const char* nameOf(Field field) {
  static const char* const names[] = {"base", "key", "kind", "name", "text", "value"};  // in the order of Field
  return names[static_cast<std::size_t>(field)];
}

std::shared_ptr<const drift::core::parse::Language> language() {
  static const std::shared_ptr<const drift::core::parse::Language> kLanguage = [] {
    auto made = std::make_shared<drift::core::parse::Language>();
    made->grammar = tree_sitter_sketch();
    made->extension = ".sk";
    made->places = {{"box_body", "in a box"}, {"group", "in a group"}, {"source_file", "at the top of the file"}};
    made->elsewhere = "at the top of the file";
    made->symbolWords = std::vector<std::pair<std::string, std::string>>{{"@", "@kind value"}};  // a tag, as sketch writes it
    for (std::size_t i = 0; i <= static_cast<std::size_t>(Field::value); ++i) made->fields.emplace_back(nameOf(static_cast<Field>(i)));
    return std::shared_ptr<const drift::core::parse::Language>(made);
  }();
  return kLanguage;
}

}  // namespace sketch
