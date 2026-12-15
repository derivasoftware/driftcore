#ifndef DRIFTCORE_KIND_BASE_HPP
#define DRIFTCORE_KIND_BASE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace kind {

/// A kind as the table holds it: its place, given in the order the table interned it, the core's bases first
/// (METADOMAIN-2 §1). A place is the run's: what names a kind across workspaces and processes is its qualified name.
using KindId = std::uint32_t;

/// A base kind as the core declares it (METADOMAIN-2 §1): its bare name, the base it sits under ("" for a root), and the
/// fields every kind under it declares. The bases are data, all written in one place (CoreBases.cpp), so a change to
/// them is one edit there.
struct Base {
  std::string name;
  std::string parent;
  std::vector<std::string> fields;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_BASE_HPP
