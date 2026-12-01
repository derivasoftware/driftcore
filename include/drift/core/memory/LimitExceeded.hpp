#ifndef DRIFT_CORE_MEMORY_LIMITEXCEEDED_HPP
#define DRIFT_CORE_MEMORY_LIMITEXCEEDED_HPP

#include <cstddef>
#include <stdexcept>
#include <string>

namespace drift {
namespace core {
namespace memory {

/// What a limit of the memory module throws, in every build, before anything is written: the type whose limit it is,
/// and the limit and the request in that type's own unit (Region bytes, Column rows, Strings names or bytes as type()
/// says, Csr nodes, Bitset ids). A std::length_error, for callers that catch the standard one.
/// Not for: misuse, which stops the program.
class LimitExceeded : public std::length_error {
 public:
  LimitExceeded(std::string type, std::size_t limit, std::size_t requested);

  const std::string& type() const noexcept { return type_; }
  std::size_t limit() const noexcept { return limit_; }
  std::size_t requested() const noexcept { return requested_; }

 private:
  std::string type_;
  std::size_t limit_;
  std::size_t requested_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_LIMITEXCEEDED_HPP
