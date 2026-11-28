#ifndef DRIFTSPEC_PALETTE_HPP
#define DRIFTSPEC_PALETTE_HPP

#include "drift/core/theme/Palette.hpp"

namespace driftspec {

/// DriftSpec's palette (driftcore L8), for the core's tests: its tokens and its pages' tokens, the stylesheet its
/// drawings carry with a rule per kind, its pages' stylesheets, and each kind's badge in a terminal: driftspec main's
/// look, so what the core writes from it is what driftspec writes.
const drift::core::theme::Palette& palette();

}  // namespace driftspec

#endif  // DRIFTSPEC_PALETTE_HPP
