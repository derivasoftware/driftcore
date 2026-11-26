#ifndef DRIFTSPEC_NOTATION_HPP
#define DRIFTSPEC_NOTATION_HPP

#include "drift/core/render/Notation.hpp"

namespace driftspec {

/// DriftSpec's words as the core draws them (driftcore L4 to L7), for the core's tests: the badge of each classifier,
/// the shape of each node kind its IR writes, how each edge kind is drawn, the actor, the sections that hold members and
/// the state diagram's curves. DriftSpec itself gives the same table to what it draws.
inline const drift::core::render::Notation& notation() {
  using N = drift::core::render::Notation;
  static const N n = [] {
    N t;
    t.badge("class", "C").badge("interface", "I").badge("enum", "E").badge("dataclass", "D").badge("function", "f");
    t.badge("struct", "S").badge("requirement", "R").badge("constraint", "K").badge("verification", "V");
    t.plainBadge("C", "A");  // a class names no classifier; an abstract one is A
    t.shape("box", N::Shape::box).shape("container", N::Shape::container).shape("note", N::Shape::note);
    t.shape("initial", N::Shape::start).shape("final", N::Shape::end).shape("state", N::Shape::capsule);
    t.shape("lifeline", N::Shape::lane);
    t.edge("inheritance", {N::Tip::triangle, N::Tip::triangle, false, true, false});
    t.edge("realization", {N::Tip::triangle, N::Tip::triangle, true, true, false});
    t.edge("composition", {N::Tip::diamondFilled, N::Tip::diamondFilled, false, false, true});
    t.edge("aggregation", {N::Tip::diamond, N::Tip::diamond, false, false, true});
    t.edge("dependency", {N::Tip::arrow, N::Tip::arrow, true, false, false});
    t.edge("association", {N::Tip::arrow, N::Tip::arrow, false, false, false});
    t.edge("attachment", {N::Tip::none, N::Tip::none, true, false, false});
    t.actor("actor").members("attributes").members("methods").curved("state");
    return t;
  }();
  return n;
}

}  // namespace driftspec

#endif  // DRIFTSPEC_NOTATION_HPP
