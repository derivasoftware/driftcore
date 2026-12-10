#ifndef DRIFTCORE_DELTA_ENTITYCHANGE_HPP
#define DRIFTCORE_DELTA_ENTITYCHANGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace delta {

/// An entity whose content changed between two versions (DS-1036): its key and kind (the later one), and the names of
/// the fields whose text changed, appeared or went, in byte order; `kind` and `parent` are named when those changed.
struct EntityChange {
  std::string key;
  std::string kind;
  std::vector<std::string> fields;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_ENTITYCHANGE_HPP
