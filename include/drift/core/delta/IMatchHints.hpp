#ifndef DRIFTCORE_DELTA_IMATCHHINTS_HPP
#define DRIFTCORE_DELTA_IMATCHHINTS_HPP

#include <string>
#include <string_view>

#include "drift/core/delta/Side.hpp"

namespace drift {
namespace core {
namespace delta {

/// What only the tool knows, asked by the ladder (REQ-01474-1). The fact base names no kind, so a name, a lineage and
/// which kinds are one another's are the tool's words: a key's name (what is the same under a renamed parent), its
/// lineage (what stays across revisions, "" for none) and whether two kinds may be one element seen two ways (a
/// function become a method). Answers are pure: the same question gets the same answer, from any thread.
class IMatchHints {
 public:
  virtual ~IMatchHints() = default;
  virtual std::string name(std::string_view key, std::string_view kind) const = 0;
  virtual std::string lineage(std::string_view key, std::string_view kind) const = 0;
  virtual bool related(std::string_view kindBefore, std::string_view kindAfter) const = 0;
  /// A key's name and lineage as the version `side` names it: what the ladder asks, each side of its own keys. One key
  /// may be in both versions and named otherwise in each (a step keyed by its place). A tool that does not tell the
  /// sides apart answers as the two-argument ones do.
  virtual std::string name(Side side, std::string_view key, std::string_view kind) const;
  virtual std::string lineage(Side side, std::string_view key, std::string_view kind) const;
  /// Whether `child` derives from `ancestor`, two keys of the version after (REQ-01496-1): what lets a member moved
  /// up to the ancestor pair with the one it was. A tool that does not say gives false, and nothing is lifted.
  virtual bool inheritsFrom(std::string_view child, std::string_view ancestor) const;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_IMATCHHINTS_HPP
