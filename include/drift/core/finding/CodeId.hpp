#ifndef DRIFTCORE_FINDING_CODEID_HPP
#define DRIFTCORE_FINDING_CODEID_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace finding {

/// A code of a language that reads its codes at run time, by its place in its catalogue's rows (DS-598), as a
/// SeverityId is a severity by its place in its table: a language whose codes are data (a domain read from a file
/// declares them) has no Code enum, and its catalogue is a Catalogue<CodeId>, whose codes are as many as its rows.
class CodeId {
 public:
  constexpr explicit CodeId(std::size_t index) : index_(index) {}

  /// Its place in the catalogue's rows.
  constexpr std::size_t index() const { return index_; }
  constexpr bool operator==(CodeId other) const { return index_ == other.index_; }
  constexpr bool operator!=(CodeId other) const { return index_ != other.index_; }

 private:
  std::size_t index_;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_CODEID_HPP
