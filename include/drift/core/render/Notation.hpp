#ifndef DRIFTCORE_RENDER_NOTATION_HPP
#define DRIFTCORE_RENDER_NOTATION_HPP

#include <map>
#include <set>
#include <string>

#include "drift/core/render/EdgeStyle.hpp"

namespace drift {
namespace core {
namespace render {

/// How a language's drawings read its words (driftcore, LEAKS L4 to L7): the IR names a node's drawing, an edge's kind,
/// a box's classifier and a diagram's kind in the language's own words, and the drawing turns each into what the core
/// knows how to draw. The language fills one Notation where it starts and hands it by const reference to what draws; the
/// core names no language. A word the notation does not hold is drawn plainly: a box with no badge letter but its own
/// initial, an edge with a text arrow and no tip in SVG, routed orthogonally. A node kind it does not name is plain.
class Notation {
 public:
  /// The shapes the core draws a node as.
  enum class Shape {
    box,        ///< a card: a head band with a badge, then its sections
    container,  ///< a frame that holds other nodes, its label at the top
    note,       ///< a folded corner and lines of prose
    start,      ///< a filled dot
    end,        ///< a bullseye
    capsule,    ///< a box with round ends, no band and no badge
    lane,       ///< a lifeline: the node makes its diagram a sequence
    plain       ///< a node of a kind the notation does not name: drawn as a box, sized without room for a badge
  };
  /// The tips the core draws at an edge's end (EdgeStyle).
  using Tip = EdgeTip;
  /// How an edge of one kind is drawn.
  using Edge = EdgeStyle;

  /// A box of `classifier` carries `letter` as its badge.
  Notation& badge(const std::string& classifier, const std::string& letter);
  /// A box with no classifier carries `letter`, or `abstractLetter` when it is abstract.
  Notation& plainBadge(const std::string& letter, const std::string& abstractLetter);
  /// A node the IR names `kind` is drawn as `shape`.
  Notation& shape(const std::string& kind, Shape shape);
  /// An edge the IR names `kind` is drawn as `edge`.
  Notation& edge(const std::string& kind, const EdgeStyle& edge);
  /// A lifeline of `classifier` is drawn as a figure, not a box.
  Notation& actor(const std::string& classifier);
  /// A section of `sectionKind` holds members (a visibility each), not names of what a closed box offers.
  Notation& members(const std::string& sectionKind);
  /// A diagram of `diagramKind` routes its edges as curves.
  Notation& curved(const std::string& diagramKind);
  /// A node of `kind` carries its badge whatever its shape: a capsule with its letter (DS-524).
  Notation& badged(const std::string& kind);
  /// A node of `kind` is drawn with a dashed frame in text; in SVG its frame is the stylesheet's, by its class (DS-524).
  Notation& dashed(const std::string& kind);
  /// The least width of a node with no stereotype, in the drawing's units (cells in text, pixels in SVG): 16 unless
  /// the language says otherwise (DS-546). A node with a stereotype is as wide as its stereotype and 16 more.
  Notation& leastWidth(int units);

  /// The badge of a box of `classifier`: the notation's letter, the plain one when it has none, or else its initial in
  /// upper case. An empty letter is no badge: none is drawn and no room is kept for it (DS-524).
  std::string badgeOf(const std::string& classifier, bool abstract) const;
  Shape shapeOf(const std::string& kind) const;
  const EdgeStyle& edgeOf(const std::string& kind) const;
  bool isActor(const std::string& classifier) const { return actors_.count(classifier) > 0; }
  bool holdsMembers(const std::string& sectionKind) const { return members_.count(sectionKind) > 0; }
  bool routesCurved(const std::string& diagramKind) const { return curved_.count(diagramKind) > 0; }
  bool isBadged(const std::string& kind) const { return badged_.count(kind) > 0; }
  bool isDashed(const std::string& kind) const { return dashed_.count(kind) > 0; }
  int leastWidthOf() const { return leastWidth_; }
  /// Whether a diagram holding a node of `kind` is a sequence.
  bool isLane(const std::string& kind) const { return shapeOf(kind) == Shape::lane; }

 private:
  std::map<std::string, std::string> badges_;
  std::string plain_;
  std::string plainAbstract_;
  std::map<std::string, Shape> shapes_;
  std::map<std::string, EdgeStyle> edges_;
  EdgeStyle plainEdge_;
  std::set<std::string> actors_;
  std::set<std::string> members_;
  std::set<std::string> curved_;
  std::set<std::string> badged_;
  std::set<std::string> dashed_;
  int leastWidth_ = 16;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_NOTATION_HPP
