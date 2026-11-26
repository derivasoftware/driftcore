#ifndef DRIFTCORE_TESTS_CAUSAL_NOTATION_HPP
#define DRIFTCORE_TESTS_CAUSAL_NOTATION_HPP

#include "drift/core/render/Notation.hpp"

/// A notation such as a causal language hands the drawing (DS-524): every node a capsule carrying its role's badge, a
/// node with no role none, a latent node dashed, a bidirected edge with a tip at each end.
inline drift::core::render::Notation causalNotation() {
  using N = drift::core::render::Notation;
  N n;
  n.badge("exposure", "E").badge("outcome", "O").plainBadge("", "");
  n.shape("node", N::Shape::capsule).shape("latent", N::Shape::capsule).badged("node").badged("latent").dashed("latent");
  n.edge("directed", {N::Tip::arrow, N::Tip::arrow, false, true, false, false});
  n.edge("bidirected", {N::Tip::arrow, N::Tip::arrow, true, false, false, true});
  return n;
}

/// X causes Y, U (latent, no role) causes both, and X and Y share a bidirected edge.
inline const char* causalDocument() {
  return R"({"ir":1,"title":"Dag","kind":"dag",
    "nodes":[{"id":"X","kind":"node","label":"smoking","classifier":"exposure"},
             {"id":"Y","kind":"node","label":"cancer","classifier":"outcome"},
             {"id":"U","kind":"latent","label":"genes"}],
    "edges":[{"from":"X","to":"Y","kind":"directed"},{"from":"U","to":"X","kind":"directed"},
             {"from":"U","to":"Y","kind":"directed"},{"from":"X","to":"Y","kind":"bidirected"}]})";
}

#endif  // DRIFTCORE_TESTS_CAUSAL_NOTATION_HPP
