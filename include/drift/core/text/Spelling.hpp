#ifndef DRIFTCORE_TEXT_SPELLING_HPP
#define DRIFTCORE_TEXT_SPELLING_HPP

#include <string>

namespace drift {
namespace core {
namespace text {

/// How two names are spelled, one against the other: what a hint that a word is misspelt reads (DS-1201 T4-1, from
/// driftspec's model::Spelling, which the rule validator's hint used).
class Spelling {
 public:
  /// One letter added, dropped or changed, or two neighbours swapped; a name is not apart from itself.
  static bool oneEditApart(const std::string& a, const std::string& b);
};

}  // namespace text
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_TEXT_SPELLING_HPP
