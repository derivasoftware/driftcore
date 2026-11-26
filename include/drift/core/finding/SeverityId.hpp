#ifndef DRIFTCORE_FINDING_SEVERITYID_HPP
#define DRIFTCORE_FINDING_SEVERITYID_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace finding {

/// A severity of a language's severity table, by its place in the table (driftcore N3, DS-522). A severity is data, a
/// row of the table the language hands its catalogue, never an enum: a language names its severities as constants
/// (`constexpr SeverityId note{2};`) and every reader asks the table what one means.
class SeverityId {
 public:
  constexpr explicit SeverityId(std::size_t index) : index_(index) {}

  /// Its place in the table.
  constexpr std::size_t index() const { return index_; }
  constexpr bool operator==(SeverityId other) const { return index_ == other.index_; }
  constexpr bool operator!=(SeverityId other) const { return index_ != other.index_; }

 private:
  std::size_t index_;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_SEVERITYID_HPP
