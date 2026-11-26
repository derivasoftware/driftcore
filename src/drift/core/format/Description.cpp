#include "drift/core/format/Description.hpp"

namespace drift {
namespace core {
namespace format {

void ADescription::describe(emit::ISink& out_sink) const {
  say(out_sink);
  out_sink.described(name());
}

}  // namespace format
}  // namespace core
}  // namespace drift
