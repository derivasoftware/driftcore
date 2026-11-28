#ifndef SKETCH_NOTATION_HPP
#define SKETCH_NOTATION_HPP

#include "drift/core/render/Notation.hpp"

namespace sketch {

/// sketch's words as the core draws them (DS-646), for the core's tests. The node and edge kinds are the drawing's
/// contract with plantuml-render (box, container, note, lifeline, state; inheritance to attachment), which the plain
/// stylesheet styles; the classifiers, their badges, the sections that hold members and the diagram drawn in curves
/// are sketch's own: a widget W, a gauge G, a dial d; a box that names none B, an abstract one X; members in "fields"
/// and "actions"; a "flow" diagram's edges curved.
inline const drift::core::render::Notation& notation() {
  using N = drift::core::render::Notation;
  static const N n = [] {
    N t;
    t.badge("widget", "W").badge("gauge", "G").badge("dial", "d");
    t.plainBadge("B", "X");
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
    t.actor("actor").members("fields").members("actions").curved("flow");
    return t;
  }();
  return n;
}

}  // namespace sketch

#endif  // SKETCH_NOTATION_HPP
