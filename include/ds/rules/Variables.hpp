#ifndef DRIFTSPEC_RULES_VARIABLES_HPP
#define DRIFTSPEC_RULES_VARIABLES_HPP

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "ds/graph/Formula.hpp"
#include "ds/graph/Finding.hpp"

namespace ds {
namespace rules {

/// The variables of one formula, each given a fixed slot once (DS-381): its ranges' variables, the variables its
/// literals write, its parameters and its columns', in the order of their names. The solver binds a variable by its
/// slot, so a candidate copies a vector of pointers instead of a map of strings; walking the slots in order walks
/// the variables by name, as the map did.
class Variables {
 public:
  explicit Variables(const graph::Formula& formula);

  /// How many variables the formula has: the size of every binding of it.
  std::size_t size() const { return names_.size(); }
  /// The slot of a variable; -1 when the formula writes no variable of that name.
  int slotOf(const std::string& name) const;
  /// The name of the variable in a slot.
  const std::string& name(std::size_t slot) const { return names_[slot]; }
  /// Whether one binding comes before another as a map of name to text would sort them: their bound slots compared
  /// as (name, text) pairs in the order of the names. A set of bindings keeps the order the evaluator always had.
  bool before(const std::vector<const std::string*>& a, const std::vector<const std::string*>& b) const;
  /// A binding as (name, text) pairs, its bound slots in the order of the names.
  std::vector<std::pair<std::string, std::string>> pairs(const std::vector<const std::string*>& bindings) const;

 private:
  void collect(const std::vector<graph::Literal>& body);

  std::vector<std::string> names_;  ///< sorted, each once
};

}  // namespace rules
}  // namespace ds

#endif  // DRIFTSPEC_RULES_VARIABLES_HPP
