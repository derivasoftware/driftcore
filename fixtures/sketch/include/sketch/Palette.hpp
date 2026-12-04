#ifndef SKETCH_PALETTE_HPP
#define SKETCH_PALETTE_HPP

#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace sketch {

/// sketch's palette (DS-646), for the core's tests: its tokens (the plain drawing's names in colours of its own and a
/// widget's badge), the plain drawing's stylesheet with one rule by kind, one page ("panel") with its tokens and its
/// stylesheet, and each kind's badge in a terminal.
const drift::core::theme::Palette& palette();
/// The theme made from palette(), once, at its first use: a test that never draws never builds it, so a test program
/// that holds many test files records no theme code against a test that does not use it.
const drift::core::theme::Theme& theme();

}  // namespace sketch

#endif  // SKETCH_PALETTE_HPP
