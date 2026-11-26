#include "driftspec/Language.hpp"

#include <cstddef>
#include <string>
#include <vector>

extern "C" const TSLanguage* tree_sitter_driftspec(void);

namespace driftspec {

const char* nameOf(ds::parse::Field field) {
  // in the order of Field, which is the grammar's
  static const char* const names[] = {
      "action",   "base",      "body",     "bound",     "call",     "code",      "condition",  "default", "definition", "else_scenario",
      "entity",   "event",     "fails",    "failure",   "family",   "field",     "from",       "guard",   "id",         "key",
      "kind",     "left",      "many",     "modifier",  "name",     "negated",   "of",         "op",      "operator",   "operators",
      "optional", "otherwise", "overload", "ownership", "package",  "parameter", "params",     "prefix",  "property",   "realises",
      "relation", "result",    "returns",  "right",     "scenario", "scope",     "show",       "subject", "symbol",     "target",
      "text",     "title",     "to",       "type",      "value",    "variable",  "visibility",
  };
  return names[static_cast<std::size_t>(field)];
}

std::shared_ptr<const drift::core::parse::Language> language() {
  static const std::shared_ptr<const drift::core::parse::Language> kLanguage = [] {
    auto made = std::make_shared<drift::core::parse::Language>();
    made->grammar = tree_sitter_driftspec();
    made->extension = ".ds";
    made->places = {{"class_body", "in a class"},        {"member_body", "in the body of a member"},
                    {"module", "in a module"},           {"package", "in a package"},
                    {"interface", "in an interface"},    {"operation", "in an operation"},
                    {"sequence", "in a sequence"},       {"state", "in a state machine"},
                    {"requirement", "in a requirement"}, {"verification", "in a verification"},
                    {"constraint", "in a constraint"},   {"usecase", "in a use case"},
                    {"diagram", "in a diagram"},         {"source_file", "at the top of the file"}};
    made->elsewhere = "at the top of the file";
    for (std::size_t i = 0; i <= static_cast<std::size_t>(ds::parse::Field::visibility); ++i)
      made->fields.emplace_back(nameOf(static_cast<ds::parse::Field>(i)));
    return std::shared_ptr<const drift::core::parse::Language>(made);
  }();
  return kLanguage;
}

}  // namespace driftspec
