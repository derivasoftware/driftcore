#ifndef DRIFTCORE_RULES_TABULATED_HPP
#define DRIFTCORE_RULES_TABULATED_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace rules {

/// A table as the engine answers it: the headings and, per row, a cell under each.
struct Tabulated {
  std::vector<std::string> columns;
  std::vector<std::vector<std::string>> rows;
  std::vector<std::vector<std::string>> kinds;  ///< how each cell reads: "" plain, "against" a no, "none" empty
  std::vector<std::string> ids;                 ///< what each row stands for: its first for's entity (DS-921)
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_TABULATED_HPP
