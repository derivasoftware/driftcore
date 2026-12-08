#ifndef DRIFTCORE_WORKSPACE_QUALIFIEDNAMES_HPP
#define DRIFTCORE_WORKSPACE_QUALIFIEDNAMES_HPP

#include <string>

#include "drift/core/workspace/Qualified.hpp"

namespace drift {
namespace core {
namespace workspace {

/// The one reading of a root prefix every tool shares (DS-1006): `root:name`, where the colon is a single one. A name's
/// own `::` (DriftSpec's `pkg@module::Class`) is never a root prefix, so `driftspec:pkg@m::C` names root `driftspec`
/// and `pkg@m::C` names none.
class QualifiedNames {
 public:
  /// `written` split at its first colon that no other colon touches, when what comes before it is a root's name (not
  /// empty, no space, no `@`, no `::`) and something comes after it; otherwise no root and the whole name local. So
  /// `a:b:c` is root `a`, local `b:c`; `:x` and `x:` name no root; a kind name reads as any name
  /// (`driftspec:structure.class` is root `driftspec`, local `structure.class`).
  static Qualified split(const std::string& written);
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_QUALIFIEDNAMES_HPP
