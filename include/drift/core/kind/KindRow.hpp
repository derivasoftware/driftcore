#ifndef DRIFTCORE_KIND_KINDROW_HPP
#define DRIFTCORE_KIND_KINDROW_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/kind/Base.hpp"

namespace drift {
namespace core {
namespace kind {

/// A kind as the kind table keeps it: its place, qualified name, parent, own fields and traits, and its ancestors as a
/// bit per place of the table, itself included, so descent is one bit test.
struct KindRow {
  KindId id;
  std::string name;
  std::optional<KindId> parent;
  std::vector<std::string> fields;
  std::vector<std::uint64_t> ancestors;  ///< a bit per place of the table: the kind itself and every ancestor
  std::vector<std::string> traits;       ///< the traits it declares of its own (METADOMAIN-2 §1)
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_KINDROW_HPP
