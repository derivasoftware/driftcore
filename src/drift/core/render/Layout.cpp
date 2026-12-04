#include "drift/core/render/Layout.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>

#include "drift/core/layout/EngineFactory.hpp"
#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/text/Text.hpp"

namespace drift {
namespace core {
namespace render {

std::pair<Point, Point> Route::labelSegment(const std::vector<Point>& points, bool loop) {
  if (loop && points.size() == 4) return {points[1], points[2]};
  size_t best = 0;
  int bestLen = -1;
  for (size_t i = 1; i < points.size(); ++i) {
    const int len = std::abs(points[i].x - points[i - 1].x) + std::abs(points[i].y - points[i - 1].y);
    if (len > bestLen) {
      bestLen = len;
      best = i - 1;
    }
  }
  return {points[best], points[best + 1]};
}

size_t Layout::longest(const std::vector<std::string>& lines) {
  size_t n = 0;
  for (const auto& l : lines) n = std::max(n, text::characters(l));
  return n;
}

Rect Layout::sizeOf(const IrNode& node) const {
  const Metrics& M = m_;
  Rect r;
  const Notation::Shape shape = notation_.shapeOf(node.kind);
  if (shape == Notation::Shape::start || shape == Notation::Shape::end || shape == Notation::Shape::ring ||
      shape == Notation::Shape::boldRing) {  // a dot, a bullseye, a ring: three characters wide and a line high (DS-442, DS-664)
    r.w = 3 * M.CHAR_W;
    r.h = M.LINE_H;
    return r;
  }
  if (shape == Notation::Shape::diamond) {  // a square on its corner, as wide as its label and the room around it (DS-664)
    r.w = r.h = static_cast<int>(text::characters(node.label)) * M.CHAR_W + 2 * M.PAD_X;
    return r;
  }
  if (shape == Notation::Shape::note) {
    const auto lines = text::linesOf(node.label);
    r.w = static_cast<int>(std::max<size_t>(1, longest(lines))) * M.CHAR_W + 2 * M.PAD_X + M.NOTE_FOLD;
    r.h = 2 * M.PAD_Y + static_cast<int>(lines.size()) * M.LINE_H;
    return r;
  }
  // room for a badge where the node carries one: a box, or a capsule its notation badges, and only for a letter (DS-524)
  const bool carriesBadge = shape == Notation::Shape::box || (shape == Notation::Shape::capsule && notation_.isBadged(node.kind));
  const bool badge = carriesBadge && !notation_.badgeOf(node.classifier, node.abstract.value_or(false)).empty();
  int textW = static_cast<int>(text::characters(node.label)) * M.CHAR_W + (badge ? M.BADGE_W : 0);
  // a node with no stereotype is at least as wide as its language says (DS-546); one with a stereotype fits it and 16 more
  textW = std::max(textW, node.stereotype.empty() ? notation_.leastWidthOf()
                                                  : static_cast<int>(text::characters(node.stereotype)) * M.CHAR_W + 16);
  int sectionLines = 0;
  for (size_t i = 0; i < node.sections.size(); ++i) {
    const auto& s = node.sections[i];
    // a row of what a closed box offers carries a badge, wider than the dot of a member's visibility (DS-244)
    const bool offered = i < node.sectionKinds.size() && !notation_.holdsMembers(node.sectionKinds[i]);
    for (const auto& line : s) textW = std::max(textW, static_cast<int>(text::characters(line)) * M.CHAR_W + (offered ? M.BADGE_W : M.DOT_W));
    sectionLines += static_cast<int>(s.size());
  }
  const int headerLines = node.stereotype.empty() ? 1 : 2;
  r.w = textW + 2 * M.PAD_X;
  r.h = 2 * M.PAD_Y + headerLines * M.LINE_H + static_cast<int>(node.sections.size()) * M.SECTION_GAP + sectionLines * M.LINE_H;
  return r;
}

// The document as a graph for the layout's layered engine (DS-392): every node a frame under its parent, in the order
// written; a container layered, sized by the engine, the width of its label given; any other node sized from its text.
// Every edge is told only whether it points up: a base above what inherits from it. The places come back as they
// went, in whole units.
LayoutResult Layout::place(const IrDocument& doc, int maxWidth, bool asItsKind) const {
  const size_t n = doc.nodes.size();
  std::map<std::string, int> index;
  for (size_t i = 0; i < n; ++i) index[doc.nodes[i].id] = static_cast<int>(i);
  std::vector<std::vector<int>> children(n);
  std::vector<int> roots;
  for (size_t i = 0; i < n; ++i) {
    const auto p = doc.nodes[i].parent.empty() ? index.end() : index.find(doc.nodes[i].parent);
    if (p != index.end() && p->second != static_cast<int>(i)) {
      children[p->second].push_back(static_cast<int>(i));
    } else {
      roots.push_back(static_cast<int>(i));
    }
  }
  std::map<std::string, int> loops;  // several loops of a node need a height each: it is tall enough for their ends
  for (const IrEdge& e : doc.edges)
    if (e.from == e.to) ++loops[e.from];
  // the number each node takes in the order the graph is read (the root is 0); a node no root reaches has none
  std::vector<std::size_t> number(n, layout::Edge::none);
  std::size_t next = 1;
  std::function<layout::Frame(int)> frameOf = [&](int i) {
    const IrNode& node = doc.nodes[i];
    number[i] = next++;
    layout::Frame f;
    if (notation_.isFrame(node.kind)) {  // a lane band is a column of its parent's lanes (DS-664)
      f.arrangement = notation_.shapeOf(node.kind) == Notation::Shape::band ? layout::Frame::Arrangement::Lane
                                                                             : layout::Frame::Arrangement::Layered;
      f.label = static_cast<double>(static_cast<int>(text::characters(node.label)) * m_.CHAR_W);
    } else {
      const Rect r = sizeOf(node);
      f.w = r.w;
      f.h = r.h;
      const auto own = loops.find(node.id);
      if (own != loops.end() && own->second > 1) f.h = std::max(r.h, 2 * (own->second + 1) * m_.LANE);
    }
    for (int c : children[i]) f.kids.push_back(frameOf(c));
    return f;
  };
  layout::Frame root;
  for (int r : roots) root.kids.push_back(frameOf(r));
  for (size_t i = 0; i < n; ++i)  // no root reaches it: its parents lead round in a circle
    if (number[i] == layout::Edge::none) throw std::invalid_argument("the box \"" + doc.nodes[i].id + "\" is inside itself, through its parents");
  layout::Graph graph;
  graph.root = &root;
  graph.maxWidth = maxWidth;
  const auto numberOf = [&](const std::string& id) {
    const auto it = index.find(id);
    return it == index.end() ? layout::Edge::none : number[it->second];
  };
  // an edge goes up a hierarchy, or orders no layer at all, as the notation says its kind does (DS-525)
  for (const IrEdge& e : doc.edges) {
    const EdgeStyle& style = notation_.edgeOf(e.kind);
    graph.edges.push_back({numberOf(e.from), numberOf(e.to), style.hierarchy, !style.outsideLayers, loopLabel(e)});
  }
  layout::Spacing spacing;
  spacing.channel = m_.CHAR_W;
  spacing.gapX = m_.GAP_X;
  spacing.gapY = m_.GAP_Y;
  spacing.lane = m_.LANE;
  spacing.lanePad = m_.LANE_PAD;
  spacing.containerPad = m_.CONTAINER_PAD;
  spacing.containerLabelH = m_.CONTAINER_LABEL_H;
  spacing.aspect = m_.ASPECT;
  const layout::Placement placed =
      layout::EngineFactory::layered(
          spacing, !asItsKind                         ? nullptr
                   : notation_.routesCurved(doc.kind) ? layout::RouterFactory::curved(spacing)
                                                      : layout::RouterFactory::orthogonal(spacing))->place(graph);
  LayoutResult out;
  out.placed.reserve(n);
  for (size_t i = 0; i < n; ++i) {
    Rect r;
    if (number[i] < placed.boxes.size()) {
      const layout::Box& b = placed.boxes[number[i]];
      r = {static_cast<int>(b.x), static_cast<int>(b.y), static_cast<int>(b.w), static_cast<int>(b.h)};
    }
    out.placed.push_back({&doc.nodes[i], r});
  }
  for (const auto& route : placed.routes) {
    Route& to = out.routes[route.first];
    for (const auto& p : route.second.points) to.points.push_back({static_cast<int>(p.first), static_cast<int>(p.second)});
    to.curve = route.second.shape == layout::Route::Shape::curve;
    if (route.second.label) to.label = Point{static_cast<int>(route.second.label->first), static_cast<int>(route.second.label->second)};
  }
  out.bounds = boundsOf(out);
  return out;
}

double Layout::loopLabel(const IrEdge& e) const {
  if (e.from != e.to) return 0;
  std::size_t widest = 0;
  for (const auto& line : text::linesOf(e.label)) widest = std::max(widest, text::characters(line));
  if (e.refs.count("change")) widest += 2;  // the mark before it
  return widest == 0 ? 0 : static_cast<double>((widest + 2) * m_.CHAR_W);
}

Rect Layout::boundsOf(const LayoutResult& result) {
  int minX = 0, minY = 0, maxX = 0, maxY = 0;
  const auto extend = [&](int x, int y) {
    minX = std::min(minX, x);
    minY = std::min(minY, y);
    maxX = std::max(maxX, x);
    maxY = std::max(maxY, y);
  };
  for (const auto& p : result.placed) {
    extend(p.rect.x, p.rect.y);
    extend(p.rect.x + p.rect.w, p.rect.y + p.rect.h);
  }
  for (const auto& r : result.routes)
    for (const auto& pt : r.second.points) extend(pt.x, pt.y);
  return Rect{minX, minY, maxX - minX, maxY - minY};
}

}  // namespace render
}  // namespace core
}  // namespace drift
