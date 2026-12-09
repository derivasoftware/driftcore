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
  g.frame(r, true, "", notation_.isDashed(n.kind));  // dashed where the notation says (DS-524)
  int y = r.y + M.PAD_Y;
  if (!n.stereotype.empty()) g.text(r.x + M.PAD_X, y++, "\xC2\xAB" + n.stereotype + "\xC2\xBB", kMuted);
  const std::string badge = notation_.badgeOf(n.classifier, n.abstract.value_or(false));  // the same letter as the SVG
  // a capsule carries no badge (DS-442) unless its notation badges it; an empty letter is no badge (DS-524)
  const bool noSlot = (shape == Notation::Shape::capsule && !notation_.isBadged(n.kind)) || badge.empty();
  if (!noSlot) {
    g.text(r.x + M.PAD_X, y, badge, pen.badgeColour(n.classifier, n.abstract.value_or(false)));
  }
  g.text(r.x + M.PAD_X + (noSlot ? 0 : M.BADGE_W), y, n.label, kName);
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

void Text::edge(Grid& g, const IrEdge& e, Route route, const std::map<std::string, const Placed*>& byId) const {
  const TextPen& pen = pen_;
  const std::string& kEdge = pen.edge;
  if (route.points.size() < 2) return;
  const Notation::Edge& style = notation_.edgeOf(e.kind);
  const bool diamond = style.atSource;  // its tip sits on the source, the whole
  const bool dashed = style.dashed;
  const std::string edgeColor = kEdge;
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
}

void Text::edgeLabel(Grid& g, const IrEdge& e, Route route, const std::map<std::string, const Placed*>& byId,
                     const std::optional<LabelPlace>& spot, const std::vector<std::string>& lines) const {
  const std::string& kMuted = pen_.muted;
  if (route.points.size() < 2) return;
  route.points = stepOff(e, route.points, byId);  // as edge draws it
  const std::vector<Point>& pts = route.points;
  const bool loop = e.from == e.to;
  if (!e.label.empty()) {
    const auto [a, b] = Route::labelSegment(pts, loop);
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
    // the first line on its top, any more under it, inside the frame (DS-904)
    const std::vector<std::string> head = f.labelLines.empty() ? std::vector<std::string>{f.node->label} : f.labelLines;
    if (f.closed) {  // over the lifelines: its body blank, its kind on its top, its label centred in it (DS-1024)
      for (int yy = top + 1; yy < bottom; ++yy)
        for (int xx = left + 1; xx < right; ++xx) g.put(xx, yy, " ", kMuted);
      const std::string& kind = f.node->classifier;
      std::vector<std::string> said = head;
      if (said[0].rfind(kind + " ", 0) == 0) said[0] = said[0].substr(kind.size() + 1);
      g.text(left + 1, top, " " + kind + " ", kMuted);
      const int last = s.rows[f.first].line, n = static_cast<int>(said.size());
      for (int l = 0; l < n; ++l)
        g.text((left + right) / 2 - static_cast<int>(text::characters(said[l])) / 2, last - (n - 1) + l, said[l], kMuted);
    } else {
      g.text(left + 1, top, " " + head[0] + " ", kMuted);
      for (std::size_t l = 1; l < head.size(); ++l) g.text(left + 2, top + static_cast<int>(l), head[l], kMuted);
    }
    for (const SequenceDivider& d : f.dividers) {
      const int yy = d.y;
      for (int xx = left + 1; xx < right; ++xx) g.put(xx, yy, "\xE2\x94\x84", kMuted);
      g.text(left + 1, yy, " " + d.label + " ", kMuted);
    }
  }
  // messages
  for (std::size_t i = 0; i < s.messages.size(); ++i) {
    const IrEdge* m = s.messages[i];
    const int y = s.rows[m->order].line;
    const int a = s.lanes[s.laneOf.at(m->from)].cx, b = s.lanes[s.laneOf.at(m->to)].cx;
    const std::string colour = kEdge;
    const std::string labelColour = kMuted;
    const std::vector<std::string> lines = i < s.labelLines.size() ? s.labelLines[i] : std::vector<std::string>{m->label};
    const int count = static_cast<int>(lines.size());
    const std::string dash = m->dashed ? "\xE2\x94\x84" : "\xE2\x94\x80";  // ┄ ─
    if (a == b) {
      g.text(a + 1, y, dash + dash + "\xE2\x94\x90", colour);                // ──┐
      g.text(a + 1, y + 1, "\xE2\x97\x80" + dash + "\xE2\x94\x98", colour);  // ◀─┘
      for (int l = 0; l < count; ++l) g.text(a + 5, y + l, lines[l], labelColour);  // down from the loop's top
      continue;
    }
    const int lo = std::min(a, b), hi = std::max(a, b);
    for (int xx = lo + 1; xx < hi; ++xx) g.put(xx, y, dash, colour);
    if (b > a)
      g.put(hi - 1, y, "\xE2\x96\xB6", colour);  // ▶
    else
      g.put(lo + 1, y, "\xE2\x97\x80", colour);  // ◀
    for (int l = 0; l < count; ++l)  // above the arrow, the last line just over it
      g.text((lo + hi) / 2 - static_cast<int>(text::characters(lines[l])) / 2, y - count + l, lines[l], labelColour);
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
  // search the SVG uses (DS-868); a loop's stays beyond it. Given a width, a drawing its labels make wider wraps its
  // longest labels, at the widest limit that keeps it within the width, down to a few characters (DS-908).
  LabelMetrics written;
  written.gap = 2, written.liftLevel = 1, written.drop = 1, written.joinOnLevel = true, written.centreOnLevel = true;
  const LabelSpot labelSpot(written);
  std::vector<Rect> boxes, containers;
  std::map<std::string, const Placed*> byId;
  for (const auto& p : lay.placed) {
    byId[p.node->id] = &p;
    (notation_.isFrame(p.node->kind) ? containers : boxes).push_back(p.rect);
  }
  struct Labels {
    std::map<size_t, LabelPlace> spots;
    std::map<size_t, std::vector<std::string>> lines;
    int minX, minY, maxX, maxY;
  };
  const int boxMinX = minX, boxMinY = minY, boxMaxX = maxX, boxMaxY = maxY;
  const auto setLabels = [&](std::size_t limit) {
    Labels l{{}, {}, boxMinX, boxMinY, boxMaxX, boxMaxY};
    std::vector<Rect> taken;
    for (size_t i = 0; i < doc.edges.size(); ++i) {
      const auto r = lay.routes.find(i);
      const IrEdge& e = doc.edges[i];
      if (r == lay.routes.end() || e.label.empty() || r->second.points.size() < 2) continue;
      std::vector<std::string> lines = text::linesOf(e.label);
      const bool wrapped = limit > 0 && text::characters(joinedOnARow(lines)) > limit;  // a loop's too (DS-909)
      if (wrapped) {  // its words on lines no longer than the limit, stacked: not joined again on one row
        std::vector<std::string> out;
        for (const auto& line : lines)
          for (auto& part : text::wrap(line, limit)) out.push_back(std::move(part));
        if (!out.empty()) lines = std::move(out);
      }
      l.lines[i] = lines;
      if (e.from == e.to) continue;
      const std::vector<Point> pts = stepOff(e, r->second.points, byId);  // as edge draws it
      const auto [a, b] = Route::labelSegment(pts, false);
      if (!wrapped) {
        const int w = static_cast<int>(text::characters(joinedOnARow(lines)));
        const LabelPlace first = a.y == b.y ? LabelPlace{Point{(a.x + b.x) / 2 - w / 2, a.y - 1}, true}  // as edge writes it
                                            : LabelPlace{Point{a.x + 2, (a.y + b.y) / 2}, false};
        l.spots[i] = labelSpot.find(first, pts, lines, boxes, taken, containers);
      } else {  // stacked over a level line, beside an upright one
        LabelMetrics stacked = written;
        stacked.joinOnLevel = false;
        stacked.liftLevel = static_cast<int>(lines.size());
        int w = 0;
        for (const auto& line : lines) w = std::max(w, static_cast<int>(text::characters(line)));
        const LabelPlace first = a.y == b.y ? LabelPlace{Point{(a.x + b.x) / 2 - w / 2, a.y - stacked.liftLevel}, false}
                                            : LabelPlace{Point{a.x + 2, (a.y + b.y) / 2}, false};
        l.spots[i] = LabelSpot(stacked).find(first, pts, lines, boxes, taken, containers);
      }
      taken.push_back(labelSpot.boxOf(l.spots[i], lines));
    }
    for (const auto& r : lay.routes) {
      const IrEdge& e = doc.edges[r.first];
      if (e.from == e.to && !e.label.empty()) {  // a loop's label is written beyond it: the canvas holds it whole
        int far = 0, wide = 0;
        for (const auto& pt : r.second.points) far = std::max(far, pt.x);
        const auto set = l.lines.find(r.first);  // as wrapped (DS-909)
        for (const auto& line : set != l.lines.end() ? set->second : text::linesOf(e.label))
          wide = std::max(wide, static_cast<int>(text::characters(line)));
        l.maxX = std::max(l.maxX, far + 2 + wide + 2);
      }
      for (const auto& pt : r.second.points) {
        l.minX = std::min(l.minX, pt.x - 1);
        l.minY = std::min(l.minY, pt.y - 2);
        l.maxX = std::max(l.maxX, pt.x + 2);
        l.maxY = std::max(l.maxY, pt.y + 2);
      }
      // and the label it writes beside the segment Route::labelSegment chooses, as edge writes it (DS-863)
      if (r.second.points.size() < 2 || e.label.empty()) continue;
      const auto& lines = l.lines.at(r.first);
      const auto [a, b] = Route::labelSegment(r.second.points, e.from == e.to);
      if (l.spots.count(r.first)) {  // where the search set it (DS-868)
        const Rect box = labelSpot.boxOf(l.spots.at(r.first), lines);
        l.minX = std::min(l.minX, box.x - 1);
        l.maxX = std::max(l.maxX, box.x + box.w + 1);
        l.minY = std::min(l.minY, box.y - 1);
        l.maxY = std::max(l.maxY, box.y + box.h + 1);
      } else if (a.y == b.y) {
        const int w = static_cast<int>(text::characters(joinedOnARow(lines)));
        l.minX = std::min(l.minX, (a.x + b.x) / 2 - w / 2 - 1);
        l.maxX = std::max(l.maxX, (a.x + b.x) / 2 - w / 2 + w + 1);
      } else {
        for (const auto& line : lines) l.maxX = std::max(l.maxX, a.x + 2 + static_cast<int>(text::characters(line)) + 1);
        l.maxY = std::max(l.maxY, (a.y + b.y) / 2 + static_cast<int>(lines.size()) + 1);
      }
    }
    return l;
  };
  // the drawing with its labels set: containers first, then every edge's line, then every label over the lines (DS-905),
  // then the boxes
  const auto paint = [&](const Labels& labels) {
    Grid g(labels.minX, labels.minY, labels.maxX - labels.minX + 1, labels.maxY - labels.minY + 1);
    std::vector<const Placed*> frames;
    for (const auto& p : lay.placed) {
      if (notation_.isFrame(p.node->kind)) frames.push_back(&p);
    }
    std::stable_sort(frames.begin(), frames.end(),
                     [](const Placed* a, const Placed* b) { return a->rect.w * a->rect.h > b->rect.w * b->rect.h; });
    for (const Placed* f : frames) container(g, *f);
    for (size_t i = 0; i < doc.edges.size(); ++i) {
      const auto r = lay.routes.find(i);
      if (r != lay.routes.end()) edge(g, doc.edges[i], r->second, byId);
    }
    for (size_t i = 0; i < doc.edges.size(); ++i) {
      const auto r = lay.routes.find(i);
      const auto spot = labels.spots.find(i);
      if (r != lay.routes.end() && labels.lines.count(i))
        edgeLabel(g, doc.edges[i], r->second, byId,
                  spot == labels.spots.end() ? std::nullopt : std::optional<LabelPlace>(spot->second), labels.lines.at(i));
    }
    for (const auto& p : lay.placed) {
      if (!notation_.isFrame(p.node->kind)) box(g, p);
    }
    return g;
  };
  // how wide it prints: its widest row, trailing blanks dropped
  const auto printed = [](const Grid& g) {
    std::size_t widest = 0;
    const std::string out = g.dump(false);
    for (std::size_t from = 0; from < out.size();) {
      const std::size_t to = std::min(out.find('\n', from), out.size());
      widest = std::max(widest, text::characters(out.substr(from, to - from)));
      from = to + 1;
    }
    return widest;
  };
  Grid g = paint(setLabels(0));
  const std::size_t room = figure.width > 0 ? static_cast<std::size_t>(figure.width) + 2 : 0;  // the width asked for
  if (room == 0 || printed(g) <= room) return g;  // nothing to wrap: drawn as always
  std::size_t longest = 0;
  for (const IrEdge& e : doc.edges) longest = std::max(longest, text::characters(joinedOnARow(text::linesOf(e.label))));
  constexpr std::size_t kLeast = 8;  // a label is not wrapped narrower than this
  // the widest limit that keeps it within the width; when none does (the boxes and lines alone are wider), the one
  // that draws it narrowest, and none at all when no limit narrows it. Where a label lands depends on its size, so how
  // wide the drawing is does not fall steadily as the limit does: every limit is tried
  std::optional<Grid> best;
  std::size_t bestWide = printed(g);
  for (std::size_t limit = longest; limit-- > kLeast;) {
    Grid wrapped = paint(setLabels(limit));
    const std::size_t wide = printed(wrapped);
    if (wide <= room) return wrapped;
    if (wide < bestWide) bestWide = wide, best.emplace(std::move(wrapped));
  }
  return best ? std::move(*best) : g;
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
    grids.push_back(isSequence(part) ? sequenceGrid(ComposerFactory::of("sequence", "text", M, notation_)->compose(part, maxWidth))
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
  if (doc.drawnAsTable()) return draw(ComposerFactory::of("table", "text", pen_.M, notation_)->compose(doc, maxWidth), color);
  if (!doc.parts.empty()) return partsGrid(doc, maxWidth).dump(color);
  if (isSequence(doc)) return draw(ComposerFactory::of("sequence", "text", pen_.M, notation_)->compose(doc, maxWidth), color);
  return draw(ComposerFactory::of("boxes", "text", pen_.M, notation_)->compose(doc, contentWidth(maxWidth)), color);
}

std::string Text::draw(const Figure& figure, bool color) const {
  return (figure.table ? tableGrid(figure) : figure.sequence ? sequenceGrid(figure) : classGrid(figure)).dump(color);
}

void Text::cells(const IrDocument& doc, int maxWidth, emit::ISink& out_sink) const {
  const Grid g = doc.drawnAsTable() ? tableGrid(ComposerFactory::of("table", "text", pen_.M, notation_)->compose(doc, maxWidth))
                 : !doc.parts.empty()                     ? partsGrid(doc, maxWidth)
                 : isSequence(doc)                        ? sequenceGrid(ComposerFactory::of("sequence", "text", pen_.M, notation_)->compose(doc, maxWidth))
                                   : classGrid(ComposerFactory::of("boxes", "text", pen_.M, notation_)->compose(doc, contentWidth(maxWidth)));
  out_sink.beginRecord().field("cells").value(g.encode(pen_.cellColours)).field("columns").integer(g.columns());
  out_sink.field("rows").integer(g.rows()).field("text").value(g.dump(false)).endRecord();
}

}  // namespace render
}  // namespace core
}  // namespace drift
