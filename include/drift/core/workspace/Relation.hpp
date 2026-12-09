#ifndef DRIFTCORE_WORKSPACE_RELATION_HPP
#define DRIFTCORE_WORKSPACE_RELATION_HPP

#include <string>

#include "drift/core/finding/Location.hpp"

namespace drift {
namespace core {
namespace workspace {

/// A relation as a file writes it, before a tool gives it a type (DS-1006): what it is from, its kind and what it is
/// to, each as written (a root prefix kept), and where it is written, so a finding the tool makes of it lands there.
/// The core gives a relation no meaning: whether its kind exists, and joins those two things, is the tool's check.
struct Relation {
  std::string from;
  std::string kind;
  std::string to;
  drift::core::finding::Location location;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_RELATION_HPP
