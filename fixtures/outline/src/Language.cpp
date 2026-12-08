#include "outline/Language.hpp"

#include <memory>

extern "C" const TSLanguage* tree_sitter_outline(void);

namespace outline {

std::shared_ptr<const drift::core::parse::Language> language() {
  static const std::shared_ptr<const drift::core::parse::Language> kLanguage = [] {
    auto made = std::make_shared<drift::core::parse::Language>();
    made->grammar = tree_sitter_outline();
    made->extension = ".ol";
    made->places = {{"class_body", "in a class"}, {"module", "in a module"}, {"package", "in a package"},
                    {"source_file", "at the top of the file"}};
    made->elsewhere = "at the top of the file";
    made->fields = {"body", "key", "name", "returns", "type", "value", "visibility"};
    return std::shared_ptr<const drift::core::parse::Language>(made);
  }();
  return kLanguage;
}

}  // namespace outline
