#include "ds/graph/Finding.hpp"

namespace ds {
namespace graph {

Finding finding(RuleCode code, const std::string& message, const Location& location, const std::string& subject) {
  struct Row {
    const char* code;
    Severity severity;
  };
  // in the order of RuleCode
  static const Row kRows[] = {
      {"E-RULE-UNKNOWN", Severity::error},        {"E-RULE-ARITY", Severity::error},  {"E-RULE-UNSAFE", Severity::error},
      {"E-RULE-UNSTRATIFIED", Severity::error},   {"E-RULE-RESERVED", Severity::error}, {"E-RULE-PATTERN", Severity::error},
      {"E-RULE-BROKEN", Severity::error},         {"W-RULE-NEVER-MATCHES", Severity::warning},
  };
  const Row& row = kRows[static_cast<std::size_t>(code)];
  return Finding{row.code, row.severity, message, location, subject};
}

}  // namespace graph
}  // namespace ds
