#include "drift/core/render/Text.hpp"

#include <algorithm>
#include <cstdlib>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/Grid.hpp"
#include "drift/core/render/Lane.hpp"
#include "drift/core/render/SequenceLayout.hpp"
#include "drift/core/render/TableLayout.hpp"
#include "drift/core/text/Text.hpp"
#include "drift/core/theme/Theme.hpp"

namespace drift {
namespace core {
namespace render {

std::string Text::joinedOnARow(const std::vector<std::string>& lines) {
  std::string joined;
  for (const auto& l : lines) joined += (joined.empty() ? "" : ", ") + l;
  return joined;
}

/// `+ abstract run(model: Model) -> list<Finding>`: visibility coloured, types coloured.
void Text::member(Grid& g, int x, int y, const std::string& line) const {
  const TextPen& pen = pen_;
  const Metrics& M = pen.M;
  const std::string& kType = pen.type;
  const std::string& kPublic = pen.publicMember;
  const std::string& kPrivate = pen.privateMember;
  const std::string& kProtected = pen.protectedMember;
  // ^\s*([+\-#~])?\s*(.*)$ read by hand, as std::regex read it (DS-687): the blanks, a visibility mark, the blanks,
  // and the rest as the body, which `.` does not let hold a \n or a \r; a line that does keeps no mark, whole
  const auto blank = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; };
  std::size_t lead = 0;
  while (lead < line.size() && blank(line[lead])) ++lead;
  std::string vis;
  if (lead < line.size() && (line[lead] == '+' || line[lead] == '-' || line[lead] == '#' || line[lead] == '~')) vis = line.substr(lead++, 1);
  while (lead < line.size() && blank(line[lead])) ++lead;
  std::string body = line.substr(lead);
  if (body.find_first_of("\n\r") != std::string::npos) {
    vis.clear();
    body = line;
  }
  if (!vis.empty()) {
    const std::string color = vis == "+" ? kPublic : vis == "-" ? kPrivate : kProtected;
    g.text(x, y, vis, color);
  }
  const int start = x + (vis.empty() ? 0 : M.DOT_W);
  // types follow ": " or "-> "; everything else is plain
  size_t i = 0;
  int col = start;
  while (i < body.size()) {
    size_t typeAt = std::string::npos;
    size_t skip = 0;
    const size_t colon = body.find(": ", i);
    const size_t arrow = body.find("-> ", i);
    if (colon != std::string::npos && (arrow == std::string::npos || colon < arrow)) {
      typeAt = colon;
      skip = 2;
    } else if (arrow != std::string::npos) {
      typeAt = arrow;
      skip = 3;
    }
    if (typeAt == std::string::npos) {
      g.text(col, y, body.substr(i));
      break;
    }
    g.text(col, y, body.substr(i, typeAt + skip - i));
    col += static_cast<int>(typeAt + skip - i);
    size_t end = typeAt + skip;
    int depth = 0;
    while (end < body.size()) {
      const char c = body[end];
      if (c == '<' || c == '(') ++depth;
      if (c == '>' || c == ')') {
        if (depth == 0) break;
        --depth;
      }
      if ((c == ',' || c == ' ' || c == '=') && depth == 0) break;
      ++end;
    }
    g.text(col, y, body.substr(typeAt + skip, end - typeAt - skip), kType);
    col += static_cast<int>(end - typeAt - skip);
    i = end;
  }
}

void Text::box(Grid& g, const Placed& p) const {
  const TextPen& pen = pen_;
  const Metrics& M = pen.M;
  const std::string& kMuted = pen.muted;
  const std::string& kName = pen.name;
  const std::string& kNote = pen.note;
  const IrNode& n = *p.node;
  const Rect& r = p.rect;
  g.clear(r);
  const Notation::Shape shape = notation_.shapeOf(n.kind);
  if (shape == Notation::Shape::start || shape == Notation::Shape::end) {  // a dot where a machine starts, a bullseye where it ends (DS-442)
    g.text(r.x + r.w / 2, r.y, shape == Notation::Shape::start ? "\xE2\x97\x8F" : "\xE2\x97\x89", kName);  // ● ◉
    return;
  }
  if (shape == Notation::Shape::ring || shape == Notation::Shape::boldRing) {  // an empty ring, a bold one; no label (DS-664)
    g.text(r.x + r.w / 2, r.y + r.h / 2, shape == Notation::Shape::ring ? "\xE2\x97\x8B" : "\xE2\x97\x8E", kName);  // ○ ◎
    return;
  }
  if (shape == Notation::Shape::diamond) {  // its label between angle brackets, at the centre (DS-664)
    const std::string mark = "<" + n.label + ">";
    g.text(r.x + std::max(0, (r.w - static_cast<int>(text::characters(mark))) / 2), r.y + r.h / 2, mark, kName);
    return;
  }
  if (shape == Notation::Shape::note) {
    g.frame(r, false, kNote);
    const auto lines = text::linesOf(n.label);
    for (size_t i = 0; i < lines.size(); ++i) g.text(r.x + M.PAD_X, r.y + M.PAD_Y + static_cast<int>(i), lines[i], kNote);
    return;
  }
  const auto change = n.refs.find("change");
  const std::string changeColor = change == n.refs.end() ? "" : pen.changeMarkOf(change->second).colour;
  g.frame(r, true, changeColor, notation_.isDashed(n.kind));  // dashed where the notation says (DS-524)
  int y = r.y + M.PAD_Y;
  if (!n.stereotype.empty()) g.text(r.x + M.PAD_X, y++, "\xC2\xAB" + n.stereotype + "\xC2\xBB", kMuted);
  const std::string badge = notation_.badgeOf(n.classifier, n.abstract.value_or(false));  // the same letter as the SVG
  // a capsule carries no badge (DS-442) unless its notation badges it; an empty letter is no badge (DS-524)
  const bool noSlot = (shape == Notation::Shape::capsule && !notation_.isBadged(n.kind)) || (badge.empty() && change == n.refs.end());
  if (noSlot) {
  } else if (change != n.refs.end()) {
    const std::string mark = pen.changeMarkOf(change->second).mark;
    g.text(r.x + M.PAD_X, y, mark, changeColor);
  } else {
    g.text(r.x + M.PAD_X, y, badge, pen.badgeColour(n.classifier, n.abstract.value_or(false)));
  }
  g.text(r.x + M.PAD_X + (noSlot ? 0 : M.BADGE_W), y, n.label, change == n.refs.end() ? kName : changeColor);
  ++y;
  // only class members are tokenised; an artefact's title is prose and stays plain
  const bool members = !n.sectionKinds.empty();
  for (size_t s = 0; s < n.sections.size(); ++s) {
    const auto& section = n.sections[s];
    g.put(r.x, y, "\xE2\x94\x9C");  // ├
    for (int x = r.x + 1; x < r.x + r.w - 1; ++x) g.put(x, y, "\xE2\x94\x80");
    g.put(r.x + r.w - 1, y, "\xE2\x94\xA4");  // ┤
    ++y;
    // what a closed box offers, all of one kind: each name with the letter a box of its own would carry (DS-244)
    const std::string offered = s < n.sectionKinds.size() && !notation_.holdsMembers(n.sectionKinds[s]) ? n.sectionKinds[s] : "";
    for (const auto& line : section) {
      if (!offered.empty()) {
        g.text(r.x + M.PAD_X, y, notation_.badgeOf(offered, false), pen.badgeColour(offered, false));
        g.text(r.x + M.PAD_X + M.BADGE_W, y++, line);
      } else if (members)
        member(g, r.x + M.PAD_X, y++, line);
      else
        g.text(r.x + M.PAD_X, y++, line);
    }
  }
}

void Text::container(Grid& g, const Placed& p) const {
  const TextPen& pen = pen_;
  const std::string& kContainer = pen.container;
  const Rect& r = p.rect;
  g.frame(r, false, kContainer);
  g.text(r.x + 2, r.y, " " + p.node->label + " ", kContainer);
}

/// The glyph of `tip` on an edge that enters its end moving in (dx, dy).
std::string Text::marker(EdgeTip tip, int dx, int dy) {
  if (tip == Notation::Tip::triangle)
    return dy < 0 ? "\xE2\x96\xB3" : dy > 0 ? "\xE2\x96\xBD" : dx < 0 ? "\xE2\x97\x81" : "\xE2\x96\xB7";  // △ ▽ ◁ ▷
  if (tip == Notation::Tip::diamondFilled) return "\xE2\x97\x86";                                         // ◆
  if (tip == Notation::Tip::diamond) return "\xE2\x97\x87";                                               // ◇
  if (tip == Notation::Tip::none) return "";
  return dy < 0 ? "\xE2\x96\xB2" : dy > 0 ? "\xE2\x96\xBC" : dx < 0 ? "\xE2\x97\x80" : "\xE2\x96\xB6";  // ▲ ▼ ◀ ▶
}

std::vector<Point> Text::stepOff(const IrEdge& e, std::vector<Point> points, const std::map<std::string, const Placed*>& byId) {
  if (e.from == e.to || points.empty()) return points;  // a loop leaves by the right side and comes back: no border to step off
  // an anchor on a top or left border names the border cell itself: step outside it
  const auto outside = [&](Point& p, const std::string& id) {
    const auto it = byId.find(id);
    if (it == byId.end()) return;
    const Rect& r = it->second->rect;
    if (p.y == r.y) p.y -= 1;
    if (p.x == r.x) p.x -= 1;
  };
  outside(points.front(), e.from);
  outside(points.back(), e.to);
  return points;
}

void Text::edge(Grid& g, const IrEdge& e, Route route, const std::map<std::string, const Placed*>& byId,
                const std::optional<LabelPlace>& spot) const {
  const TextPen& pen = pen_;
  const std::string& kMuted = pen.muted;
  const std::string& kEdge = pen.edge;
  if (route.points.size() < 2) return;
  const Notation::Edge& style = notation_.edgeOf(e.kind);
  const bool diamond = style.atSource;  // its tip sits on the source, the whole
  const auto change = e.refs.find("change");
  const bool removed = change != e.refs.end() && change->second == "removed";
  const bool dashed = removed || style.dashed;
  const std::string edgeColor = change == e.refs.end() ? std::string(kEdge) : pen.changeMarkOf(change->second).colour;
  const bool loop = e.from == e.to;
  route.points = stepOff(e, route.points, byId);
  std::vector<Point>& pts = route.points;
  for (size_t i = 1; i < pts.size(); ++i) {
    const Point a = pts[i - 1], b = pts[i];
    const bool horizontal = a.y == b.y;
    const int steps = horizontal ? std::abs(b.x - a.x) : std::abs(b.y - a.y);
    const int dx = horizontal ? (b.x > a.x ? 1 : -1) : 0;
    const int dy = horizontal ? 0 : (b.y > a.y ? 1 : -1);
    for (int s = 0; s <= steps; ++s) {
      const int x = a.x + dx * s, y = a.y + dy * s;
      const bool corner = (s == 0 && i > 1) || (s == steps && i + 1 < pts.size());
      if (corner) {
        // which way the line turns at this point
        const Point prev = (s == 0 && i > 1) ? pts[i - 2] : a;  // a zero-length first segment has no point before it (DS-716)
        const Point next = s == 0 ? b : pts[i + 1];
        const bool up = prev.y < y || next.y < y;
        const bool left = prev.x < x || next.x < x;
        const bool down = prev.y > y || next.y > y;
        const bool right = prev.x > x || next.x > x;
        std::string glyph = "\xE2\x94\xBC";
        if (up && right)
          glyph = "\xE2\x94\x94";  // └
        else if (up && left)
          glyph = "\xE2\x94\x98";  // ┘
        else if (down && right)
          glyph = "\xE2\x94\x8C";  // ┌
        else if (down && left)
          glyph = "\xE2\x94\x90";  // ┐
        g.put(x, y, glyph, edgeColor);
      } else {
        g.line(x, y, horizontal, dashed, edgeColor);
      }
    }
  }
  // the head: on the target end, or on the source end for a diamond (the whole holds it)
  const Point tail = pts.front(), head = pts.back();
  const Point before = pts[pts.size() - 2];
  if (diamond) {
    g.put(tail.x, tail.y, marker(style.text, 0, 0), edgeColor);
    const std::string m = marker(Notation::Tip::arrow, head.x - before.x, head.y - before.y);
    if (e.label.empty()) (void)m;
  } else {
    const std::string m = marker(style.text, head.x - before.x, head.y - before.y);
    if (!m.empty()) g.put(head.x, head.y, m, edgeColor);
    if (style.bothEnds && !m.empty()) {  // and at the source, pointing out of it (DS-524)
      const Point after = pts[1];
      g.put(tail.x, tail.y, marker(style.text, tail.x - after.x, tail.y - after.y), edgeColor);
    }
  }
  if (!e.label.empty() || change != e.refs.end()) {
    const auto [a, b] = Route::labelSegment(pts, loop);
    const auto lines = text::linesOf(change == e.refs.end() ? e.label : pen.changeMarkOf(change->second).mark + std::string(" ") + e.label);
    if (spot) {  // clear of the boxes (DS-868)
      if (spot->joined) {
        g.text(spot->at.x, spot->at.y, joinedOnARow(lines), kMuted);
      } else {
        for (size_t i = 0; i < lines.size(); ++i) g.text(spot->at.x, spot->at.y + static_cast<int>(i), lines[i], kMuted);
      }
    } else if (a.y == b.y) {
      const std::string joined = joinedOnARow(lines);
      g.text((a.x + b.x) / 2 - static_cast<int>(text::characters(joined)) / 2, a.y - 1, joined, kMuted);
    } else {
      for (size_t i = 0; i < lines.size(); ++i) g.text(a.x + 2, (a.y + b.y) / 2 + static_cast<int>(i), lines[i], kMuted);
    }
  }
}

Grid Text::sequenceGrid(const Figure& figure) const {
  const TextPen& pen = pen_;
  const std::string& kMuted = pen.muted;
  const std::string& kName = pen.name;
  const std::string& kEdge = pen.edge;
  const SequenceLayout& s = *figure.sequence;
  if (s.lanes.empty()) return Grid(0, 0, 1, 1);
  const int rows = s.height;
  Grid g(0, 0, s.width, rows);
  // lifelines
  for (const Lane& l : s.lanes) {
    const int x0 = l.cx - l.headW / 2;
    g.frame(Rect{x0, s.margin, l.headW, s.headHeight}, true, "");
    g.text(x0 + 2, s.margin + s.headHeight / 2, l.node->label, kName);
    for (int y = s.margin + s.headHeight; y < rows; ++y) g.put(l.cx, y, "\xE2\x94\x86", kMuted);  // ┆
  }
  // frames, where they were placed
  for (const SequenceFrame& f : s.frames) {
    const int left = f.left, right = f.right, top = f.top, bottom = f.bottom;
    for (int xx = left; xx <= right; ++xx) {
      g.put(xx, top, "\xE2\x94\x80", kMuted);
      g.put(xx, bottom, "\xE2\x94\x80", kMuted);
    }
    for (int yy = top + 1; yy < bottom; ++yy) {
      g.put(left, yy, "\xE2\x94\x82", kMuted);
      g.put(right, yy, "\xE2\x94\x82", kMuted);
    }
    g.put(left, top, "\xE2\x94\x8C", kMuted);
    g.put(right, top, "\xE2\x94\x90", kMuted);
    g.put(left, bottom, "\xE2\x94\x94", kMuted);
    g.put(right, bottom, "\xE2\x94\x98", kMuted);
    g.text(left + 1, top, " " + f.node->label + " ", kMuted);
    for (const SequenceDivider& d : f.dividers) {
      const int yy = d.y;
      for (int xx = left + 1; xx < right; ++xx) g.put(xx, yy, "\xE2\x94\x84", kMuted);
      g.text(left + 1, yy, " " + d.label + " ", kMuted);
    }
  }
  // messages; a diff marks them: + added, - removed, ~ changed
  for (const IrEdge* m : s.messages) {
    const int y = s.rows[m->order].line;
    const int a = s.lanes[s.laneOf.at(m->from)].cx, b = s.lanes[s.laneOf.at(m->to)].cx;
    const auto change = m->refs.find("change");
    const std::string colour = change == m->refs.end() ? std::string(kEdge) : pen.changeMarkOf(change->second).colour;
    const std::string labelColour = change == m->refs.end() ? std::string(kMuted) : colour;
    const std::string label = change == m->refs.end() ? m->label : pen.changeMarkOf(change->second).mark + std::string(" ") + m->label;
    const std::string dash =
        m->dashed || (change != m->refs.end() && change->second == "removed") ? "\xE2\x94\x84" : "\xE2\x94\x80";  // ┄ ─
    if (a == b) {
      g.text(a + 1, y, dash + dash + "\xE2\x94\x90", colour);                // ──┐
      g.text(a + 1, y + 1, "\xE2\x97\x80" + dash + "\xE2\x94\x98", colour);  // ◀─┘
      g.text(a + 5, y, label, labelColour);
      continue;
    }
    const int lo = std::min(a, b), hi = std::max(a, b);
    for (int xx = lo + 1; xx < hi; ++xx) g.put(xx, y, dash, colour);
    if (b > a)
      g.put(hi - 1, y, "\xE2\x96\xB6", colour);  // ▶
    else
      g.put(lo + 1, y, "\xE2\x97\x80", colour);  // ◀
    g.text((lo + hi) / 2 - static_cast<int>(text::characters(label)) / 2, y - 1, label, labelColour);
  }
  return g;
}

Grid Text::classGrid(const Figure& figure) const {
  const IrDocument& doc = figure.document();
  const LayoutResult& lay = figure.layout;
  int minX = 0, minY = 0, maxX = 1, maxY = 1;
  for (const auto& p : lay.placed) {
    minX = std::min(minX, p.rect.x - 1);
    minY = std::min(minY, p.rect.y - 1);
    maxX = std::max(maxX, p.rect.x + p.rect.w + 1);
    maxY = std::max(maxY, p.rect.y + p.rect.h + 1);
  }
  // where each label the router left unplaced is written, clear of the boxes and of the labels written before it, by the
  // search the SVG uses (DS-868); a loop's stays beyond it
  LabelMetrics written;
  written.gap = 2, written.liftLevel = 1, written.drop = 1, written.joinOnLevel = true, written.centreOnLevel = true;
  const LabelSpot labelSpot(written);
  std::vector<Rect> boxes, taken;
  std::map<std::string, const Placed*> byId;
  for (const auto& p : lay.placed) {
    byId[p.node->id] = &p;
    if (!notation_.isFrame(p.node->kind)) boxes.push_back(p.rect);
  }
  std::map<size_t, LabelPlace> spots;
  for (size_t i = 0; i < doc.edges.size(); ++i) {
    const auto r = lay.routes.find(i);
    const IrEdge& e = doc.edges[i];
    const auto change = e.refs.find("change");
    if (r == lay.routes.end() || (e.label.empty() && change == e.refs.end()) || e.from == e.to || r->second.points.size() < 2) continue;
    const auto lines = text::linesOf(change == e.refs.end() ? e.label : pen_.changeMarkOf(change->second).mark + std::string(" ") + e.label);
    const std::vector<Point> pts = stepOff(e, r->second.points, byId);  // as edge draws it
    const auto [a, b] = Route::labelSegment(pts, false);
    const int w = static_cast<int>(text::characters(joinedOnARow(lines)));
    const LabelPlace first = a.y == b.y ? LabelPlace{Point{(a.x + b.x) / 2 - w / 2, a.y - 1}, true}  // as edge writes it
                                        : LabelPlace{Point{a.x + 2, (a.y + b.y) / 2}, false};
    spots[i] = labelSpot.find(first, pts, lines, boxes, taken);
    taken.push_back(labelSpot.boxOf(spots[i], lines));
  }
  for (const auto& r : lay.routes) {
    const IrEdge& e = doc.edges[r.first];
    if (e.from == e.to && !e.label.empty()) {  // a loop's label is written beyond it: the canvas holds it whole
      int far = 0, wide = 0;
      for (const auto& pt : r.second.points) far = std::max(far, pt.x);
      for (const auto& line : text::linesOf(e.label)) wide = std::max(wide, static_cast<int>(text::characters(line)));
      maxX = std::max(maxX, far + 2 + wide + 2);
    }
    for (const auto& pt : r.second.points) {
      minX = std::min(minX, pt.x - 1);
      minY = std::min(minY, pt.y - 2);
      maxX = std::max(maxX, pt.x + 2);
      maxY = std::max(maxY, pt.y + 2);
    }
    // and the label it writes beside the segment Route::labelSegment chooses, as edge writes it (DS-863)
    if (r.second.points.size() < 2) continue;
    const auto change = e.refs.find("change");
    if (e.label.empty() && change == e.refs.end()) continue;
    const auto lines = text::linesOf(change == e.refs.end() ? e.label : pen_.changeMarkOf(change->second).mark + std::string(" ") + e.label);
    const auto [a, b] = Route::labelSegment(r.second.points, e.from == e.to);
    if (spots.count(r.first)) {  // where the search set it (DS-868)
      const Rect box = labelSpot.boxOf(spots.at(r.first), lines);
      minX = std::min(minX, box.x - 1);
      maxX = std::max(maxX, box.x + box.w + 1);
      minY = std::min(minY, box.y - 1);
      maxY = std::max(maxY, box.y + box.h + 1);
    } else if (a.y == b.y) {
      const int w = static_cast<int>(text::characters(joinedOnARow(lines)));
      minX = std::min(minX, (a.x + b.x) / 2 - w / 2 - 1);
      maxX = std::max(maxX, (a.x + b.x) / 2 - w / 2 + w + 1);
    } else {
      for (const auto& l : lines) maxX = std::max(maxX, a.x + 2 + static_cast<int>(text::characters(l)) + 1);
      maxY = std::max(maxY, (a.y + b.y) / 2 + static_cast<int>(lines.size()) + 1);
    }
  }
  Grid g(minX, minY, maxX - minX + 1, maxY - minY + 1);
  // outer containers first, then edges, then boxes over the edges, then the labels
  std::vector<const Placed*> frames;
  for (const auto& p : lay.placed) {
    if (notation_.isFrame(p.node->kind)) frames.push_back(&p);
  }
  std::stable_sort(frames.begin(), frames.end(),
                   [](const Placed* a, const Placed* b) { return a->rect.w * a->rect.h > b->rect.w * b->rect.h; });
  for (const Placed* f : frames) container(g, *f);
  for (size_t i = 0; i < doc.edges.size(); ++i) {
    const auto r = lay.routes.find(i);
    const auto spot = spots.find(i);
    if (r != lay.routes.end()) edge(g, doc.edges[i], r->second, byId, spot == spots.end() ? std::nullopt : std::optional<LabelPlace>(spot->second));
  }
  for (const auto& p : lay.placed) {
    if (!notation_.isFrame(p.node->kind)) box(g, p);
  }
  return g;
}

bool Text::isSequence(const IrDocument& doc) const {
  for (const auto& n : doc.nodes) {
    if (notation_.isLane(n.kind)) return true;
  }
  return false;
}

/// The grid keeps a one-cell margin on each side: the layout gets the rest.
int Text::contentWidth(int maxWidth) { return maxWidth > 0 ? std::max(10, maxWidth - 2) : 0; }

Grid Text::tableGrid(const Figure& figure) const {
  const TextPen& pen = pen_;
  const std::string& kMuted = pen.muted;
  const std::string& kAgainst = pen.against;
  const IrTable& t = *figure.document().table;  // drawn as a table only when it has one
  const TableLayout& L = *figure.table;
  Grid g(0, 0, L.width, L.height);
  const auto column = [&](std::size_t c, int top, int bottom, const std::vector<std::string>& lines, const std::string& colour) {
    const int x = L.columnX[c];
    for (int y = top; y < bottom; ++y) {
      if (c > 0) g.put(x, y, "\xE2\x94\x82", kMuted);  // │
    }
    for (std::size_t l = 0; l < lines.size() && top + static_cast<int>(l) < bottom; ++l)
      g.text(x + L.padX, top + static_cast<int>(l), lines[l], colour);
  };
  // the headings, a rule under them
  const int rule = L.headHeight - 1;
  column(0, 0, rule, L.corner, "");
  for (std::size_t c = 0; c < t.columns.size(); ++c) column(c + 1, 0, rule, L.headings[c], "");
  for (int x = 0; x < L.width; ++x) g.put(x, rule, "\xE2\x94\x80", kMuted);                              // ─
  for (std::size_t c = 1; c < L.columnX.size(); ++c) g.put(L.columnX[c], rule, "\xE2\x94\xBC", kMuted);  // ┼
  for (std::size_t r = 0; r < t.rows.size(); ++r) {
    const int top = L.rowY[r], bottom = L.rowY[r] + L.rowHeight[r];
    column(0, top, bottom, L.labels[r], "");
    for (std::size_t c = 0; c < t.columns.size() && c < t.rows[r].cells.size(); ++c) {
      const IrCell& cell = t.rows[r].cells[c];
      column(c + 1, top, bottom, L.cells[r][c], cell.kind == "against" ? kAgainst : cell.kind == "none" ? kMuted : "");
    }
  }
  return g;
}

Grid Text::partsGrid(const IrDocument& doc, int maxWidth) const {
  const TextPen& pen = pen_;
  const Metrics& M = pen.M;
  std::vector<Grid> grids;
  int w = 1, h = 0;
  for (const auto& name : doc.parts) {
    const IrDocument part = doc.part(name);
    grids.push_back(isSequence(part) ? sequenceGrid(ComposerFactory::of("sequence", "text", M, notation_)->compose(part, 0))
                                     : classGrid(ComposerFactory::of("boxes", "text", M, notation_)->compose(part, contentWidth(maxWidth))));
    w = std::max(w, grids.back().columns());
    h += grids.back().rows() + (h ? 1 : 0);
  }
  Grid all(0, 0, w, std::max(1, h));
  int row = 0;
  for (const auto& g : grids) {
    all.paste(g, row);
    row += g.rows() + 1;
  }
  return all;
}

Text::Text(const theme::Theme& theme, const Notation& notation) : pen_(theme), notation_(notation) {}

std::string Text::render(const IrDocument& doc, bool color, int maxWidth) const {
  if (doc.table && !doc.table->columns.empty()) return draw(ComposerFactory::of("table", "text", pen_.M, notation_)->compose(doc, 0), color);
  if (!doc.parts.empty()) return partsGrid(doc, maxWidth).dump(color);
  if (isSequence(doc)) return draw(ComposerFactory::of("sequence", "text", pen_.M, notation_)->compose(doc, 0), color);
  return draw(ComposerFactory::of("boxes", "text", pen_.M, notation_)->compose(doc, contentWidth(maxWidth)), color);
}

std::string Text::draw(const Figure& figure, bool color) const {
  return (figure.table ? tableGrid(figure) : figure.sequence ? sequenceGrid(figure) : classGrid(figure)).dump(color);
}

void Text::cells(const IrDocument& doc, int maxWidth, emit::ISink& out_sink) const {
  const Grid g = doc.table && !doc.table->columns.empty() ? tableGrid(ComposerFactory::of("table", "text", pen_.M, notation_)->compose(doc, 0))
                 : !doc.parts.empty()                     ? partsGrid(doc, maxWidth)
                 : isSequence(doc)                        ? sequenceGrid(ComposerFactory::of("sequence", "text", pen_.M, notation_)->compose(doc, 0))
                                   : classGrid(ComposerFactory::of("boxes", "text", pen_.M, notation_)->compose(doc, contentWidth(maxWidth)));
  out_sink.beginRecord().field("cells").value(g.encode(pen_.cellColours)).field("columns").integer(g.columns());
  out_sink.field("rows").integer(g.rows()).field("text").value(g.dump(false)).endRecord();
}

}  // namespace render
}  // namespace core
}  // namespace drift
