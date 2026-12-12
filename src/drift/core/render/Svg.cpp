#include "drift/core/render/Svg.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <map>
#include <optional>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "drift/core/render/MemberLine.hpp"
#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/EdgeMarkup.hpp"
#include "drift/core/render/Lane.hpp"
#include "drift/core/render/SequenceLayout.hpp"
#include "drift/core/render/TableLayout.hpp"
#include "drift/core/render/LabelSpot.hpp"
#include "drift/core/text/Text.hpp"
#include "drift/core/theme/Writers.hpp"

namespace drift {
namespace core {
namespace render {

int Svg::labelWidth(const std::vector<std::string>& lines) const {
  std::size_t widest = 0;
  for (const auto& l : lines) widest = std::max(widest, text::characters(l));
  return static_cast<int>(widest) * metrics_.CHAR_W * 11 / 12;  // 11 px text in the 12 px font's advance
}

int Svg::nameWidth(const std::string& name) const {
  const int n = static_cast<int>(text::characters(name));
  return labelWidth({name}) + (2 * n + 4) / 5;  // a container's name is spaced .4 px a letter (the theme's .pr-header), rounded up
}

Point Svg::besideTheMiddle(const std::vector<Point>& points, bool loop) {
  const auto [a, b] = Route::labelSegment(points, loop);
  return {(a.x + b.x) / 2 + 6, (a.y + b.y) / 2 + (loop ? 4 : -4)};  // a loop's in the middle of it, clear of the one round it
}

std::string Svg::markerOf(EdgeTip tip) {
  switch (tip) {
    case Notation::Tip::triangle:
      return "tri";
    case Notation::Tip::diamondFilled:
      return "diamond-filled";
    case Notation::Tip::diamond:
      return "diamond";
    case Notation::Tip::arrow:
      return "arrow";
    case Notation::Tip::none:
      break;
  }
  return "";
}

const char* const Svg::kSeqScript = R"JS(
(function () {
  var root = document.getElementById('%ROOT%');
  if (!root || root.dataset.wired) return;
  root.dataset.wired = '1';
  var rows = Array.prototype.slice.call(root.querySelectorAll('.pr-row')).map(function (el) {
    return { el: el, row: +el.dataset.row, y: +el.dataset.y, h: +el.dataset.h, span: el.dataset.refSpan };
  }).sort(function (a, b) { return a.row - b.row; });
  var frames = Array.prototype.slice.call(root.querySelectorAll('.pr-frame'));
  var lines = Array.prototype.slice.call(root.querySelectorAll('.pr-lifeline-line'));
  var collapsed = {};
  function relayout() {
    var hidden = {};
    rows.forEach(function (r) {
      if (!collapsed[r.row] || !r.span) return;
      var ab = r.span.split('-').map(Number);
      rows.forEach(function (q) { if (q.row >= ab[0] && q.row <= ab[1]) hidden[q.row] = true; });
    });
    var shift = 0, shiftOf = {}, endOf = {};
    rows.forEach(function (r) {
      shiftOf[r.row] = shift;
      if (hidden[r.row]) { r.el.style.display = 'none'; shift += r.h; return; }
      r.el.style.display = '';
      r.el.setAttribute('transform', 'translate(0,' + (-shift) + ')');
      r.el.classList.toggle('pr-collapsed', !!collapsed[r.row]);
      endOf[r.row] = r.y + r.h - shift;
    });
    frames.forEach(function (f) {
      var first = +f.dataset.first, last = +f.dataset.last, top = +f.dataset.top, bottom = +f.dataset.bottom;
      var lastVisible = -1;
      for (var q = last; q >= first; q--) { if (!hidden[q] && endOf[q] !== undefined) { lastVisible = q; break; } }
      if (hidden[first] || lastVisible < 0) { f.style.display = 'none'; return; }
      f.style.display = '';
      var newTop = top - shiftOf[first];
      var newBottom = lastVisible === last ? bottom - shiftOf[last] : endOf[lastVisible] - 2;
      f.setAttribute('transform', 'translate(0,' + newTop + ')');
      f.querySelector('rect').setAttribute('height', Math.max(24, newBottom - newTop));
      Array.prototype.forEach.call(f.querySelectorAll('[data-divider-row]'), function (d) {
        var row = +d.dataset.dividerRow, dy = +d.dataset.y - shiftOf[row] - newTop;
        if (d.tagName === 'line') { d.setAttribute('y1', dy); d.setAttribute('y2', dy); } else { d.setAttribute('y', dy + 4); }
        d.style.display = hidden[row] ? 'none' : '';
      });
    });
    lines.forEach(function (l) { l.setAttribute('y2', +l.dataset.y2 - shift); });
    var vb = root.dataset.viewbox.split(' ').map(Number);
    vb[3] -= shift;
    root.setAttribute('viewBox', vb.join(' '));
    root.setAttribute('height', vb[3]);
  }
  rows.forEach(function (r) {
    if (!r.span) return;
    r.el.classList.add('pr-expandable');
    r.el.addEventListener('click', function (e) { e.preventDefault(); collapsed[r.row] = !collapsed[r.row]; relayout(); });
  });
  function focus(ids, rowEl) {
    root.classList.add('pr-focusing');
    Array.prototype.forEach.call(root.querySelectorAll('.pr-lifeline'), function (el) { el.classList.toggle('pr-focus', !!ids[el.dataset.id]); });
    rows.forEach(function (r) { r.el.classList.toggle('pr-focus', rowEl ? r.el === rowEl : !!(ids[r.el.dataset.from] || ids[r.el.dataset.to])); });
  }
  function unfocus() {
    root.classList.remove('pr-focusing');
    Array.prototype.forEach.call(root.querySelectorAll('.pr-focus'), function (el) { el.classList.remove('pr-focus'); });
  }
  Array.prototype.forEach.call(root.querySelectorAll('.pr-lifeline'), function (l) {
    l.addEventListener('mouseenter', function () { var ids = {}; ids[l.dataset.id] = true; focus(ids); });
    l.addEventListener('mouseleave', unfocus);
  });
  rows.forEach(function (r) {
    r.el.addEventListener('mouseenter', function () { var ids = {}; ids[r.el.dataset.from] = true; ids[r.el.dataset.to] = true; focus(ids, r.el); });
    r.el.addEventListener('mouseleave', unfocus);
  });
})();
)JS";

/// FNV-1a of the title in base 36, as shared.ts idPrefix: several SVGs share one page.
std::string Svg::idPrefix(const std::string& title) {
  uint32_t h = 0x811c9dc5u;
  for (unsigned char c : title) {
    h ^= c;
    h *= 0x01000193u;
  }
  std::string digits;
  if (h == 0) digits = "0";
  while (h > 0) {
    const uint32_t d = h % 36;
    digits.insert(digits.begin(), static_cast<char>(d < 10 ? '0' + d : 'a' + d - 10));
    h /= 36;
  }
  return "pr" + digits + "-";
}

std::string Svg::markers(const std::string& px) {
  return "\n  <marker id=\"" + px +
         "tri\" viewBox=\"0 0 14 12\" refX=\"13\" refY=\"6\" markerWidth=\"14\" markerHeight=\"12\" orient=\"auto\"><path d=\"M1,1 L13,6 "
         "L1,11 Z\"/></marker>"
         "\n  <marker id=\"" +
         px +
         "diamond-filled\" viewBox=\"0 0 16 10\" refX=\"15\" refY=\"5\" markerWidth=\"16\" markerHeight=\"10\" orient=\"auto\"><path "
         "class=\"pr-filled\" d=\"M1,5 L8,1 L15,5 L8,9 Z\"/></marker>"
         "\n  <marker id=\"" +
         px +
         "diamond\" viewBox=\"0 0 16 10\" refX=\"15\" refY=\"5\" markerWidth=\"16\" markerHeight=\"10\" orient=\"auto\"><path d=\"M1,5 "
         "L8,1 L15,5 L8,9 Z\"/></marker>"
         "\n  <marker id=\"" +
         px +
         "arrow\" viewBox=\"0 0 12 12\" refX=\"11\" refY=\"6\" markerWidth=\"12\" markerHeight=\"12\" orient=\"auto\"><path "
         "class=\"pr-open\" d=\"M1,1 L11,6 L1,11\"/></marker>\n";
}

std::string Svg::startMarkers(const std::string& px) {
  std::string out = markers(px);
  // diamond-filled before diamond: each id is replaced whole, up to its closing quote
  for (const char* name : {"tri", "diamond-filled", "diamond", "arrow"}) {
    const std::string id = "id=\"" + px + name + "\"";
    const std::size_t at = out.find(id);
    if (at != std::string::npos) out.replace(at, id.size(), "id=\"" + px + name + "-start\"");
  }
  for (std::size_t at = out.find("orient=\"auto\""); at != std::string::npos; at = out.find("orient=\"auto\"", at + 1))
    out.replace(at, 13, "orient=\"auto-start-reverse\"");
  return out;
}

/// Split on top-level commas: generics and parentheses stay whole.
std::vector<std::string> Svg::splitParams(const std::string& text) {
  std::vector<std::string> out;
  int depth = 0;
  std::string current;
  for (char c : text) {
    if (c == '(' || c == '[' || c == '<' || c == '{') ++depth;
    if (c == ')' || c == ']' || c == '>' || c == '}') --depth;
    if (c == ',' && depth == 0) {
      out.push_back(current);
      current.clear();
    } else {
      current += c;
    }
  }
  if (!std::string(text::trimSpaces(current)).empty()) out.push_back(current);
  return out;
}

std::string Svg::typed(const std::string& type) {
  return "<tspan class=\"pr-type\">" + text::escapeXml(std::string(text::trimSpaces(type))) + "</tspan>";
}

/// One member line of `ds render` (`+ abstract run(model: Model) -> list<Finding>`,
/// `- items: list<T> = 0`) tokenised into the engine's syntax-coloured tspans.
std::pair<std::string, std::string> Svg::memberMarkup(const std::string& line) {
  static const std::map<char, std::string> visibility = {{'+', "public"}, {'-', "private"}, {'#', "protected"}, {'~', "package"}};
  const MemberLine member = MemberLine::of(line);
  if (!member.read) return {"", text::escapeXml(line)};
  const std::string vis = member.visibility ? visibility.at(member.visibility) : "";
  const std::string& modifiers = member.modifiers;
  std::string nameClass = "pr-name";
  if (modifiers.find("static") != std::string::npos) nameClass += " pr-static";
  if (modifiers.find("abstract") != std::string::npos) nameClass += " pr-abstract-member";
  if (member.form == MemberLine::Form::Method) {
    std::string params;
    for (const auto& p : splitParams(member.parameters)) {
      if (!params.empty()) params += "<tspan class=\"pr-punct\">, </tspan>";
      const auto colon = p.find(':');
      params += colon == std::string::npos
                    ? "<tspan class=\"pr-param\">" + text::escapeXml(std::string(text::trimSpaces(p))) + "</tspan>"
                    : "<tspan class=\"pr-param\">" + text::escapeXml(std::string(text::trimSpaces(p.substr(0, colon)))) +
                          "</tspan><tspan class=\"pr-punct\">: </tspan>" + typed(p.substr(colon + 1));
    }
    const std::string returns = member.typed ? "<tspan class=\"pr-punct\"> -> </tspan>" + typed(member.type) : "";
    return {vis, "<tspan class=\"" + nameClass + "\">" + text::escapeXml(member.name) + "</tspan><tspan class=\"pr-punct\">(</tspan>" +
                     params + "<tspan class=\"pr-punct\">)</tspan>" + returns};
  }
  if (member.form == MemberLine::Form::Attribute) {
    const std::string def = member.defaulted ? "<tspan class=\"pr-punct\"> = </tspan><tspan class=\"pr-param\">" +
                                                text::escapeXml(std::string(text::trimSpaces(member.defaultValue))) + "</tspan>"
                                          : "";
    return {vis, "<tspan class=\"" + nameClass + "\">" + text::escapeXml(member.name) + "</tspan><tspan class=\"pr-punct\"> : </tspan>" +
                     typed(member.type) + def};
  }
  return {vis, "<tspan class=\"" + nameClass + "\">" + text::escapeXml(member.body) + "</tspan>"};
}

std::string Svg::emitNode(const Placed& p, const std::string& px) const {
  const Metrics& M = metrics_;
  const IrNode& n = *p.node;
  const Rect& r = p.rect;
  const Notation::Shape shape = notation_.shapeOf(n.kind);
  std::string classes = notation_.classesOf(n.kind);
  if (shape == Notation::Shape::capsule) classes += " pr-box";  // a capsule is a box with round ends: it takes a box's frame (DS-442)
  if (!n.classifier.empty()) classes += " " + notation_.classifierClassOf(n.classifier);
  if (!n.stereotype.empty()) {
    std::string st;
    for (char c : n.stereotype) st += std::isalnum(static_cast<unsigned char>(c)) ? c : '-';
    classes += " pr-stereotype-" + st;
  }
  if (n.abstract.value_or(false)) classes += " pr-abstract";
  std::ostringstream out;
  out << "<g id=\"" << px << text::escapeXml(n.id) << "\" data-id=\"" << text::escapeXml(n.id) << "\" class=\"" << classes << "\""
      << dataAttrs(n.refs) << ">";
  if (!n.title.empty()) out << "<title>" << text::escapeXml(n.title) << "</title>";
  if (shape == Notation::Shape::container || shape == Notation::Shape::band) {
    // a lane band keeps square corners, so the next one shares its side (DS-664)
    out << "<rect x=\"" << r.x << "\" y=\"" << r.y << "\" width=\"" << r.w << "\" height=\"" << r.h << "\""
        << (shape == Notation::Shape::container ? " rx=\"6\"" : "") << "/>";
    // a container's name is drawn over the lines, in draw(), on a patch of its colour (DS-891); a band keeps its own
    if (shape == Notation::Shape::band)
      out << "<text class=\"pr-header\" x=\"" << r.x + 10 << "\" y=\"" << r.y + 15 << "\">" << text::escapeXml(n.label) << "</text>";
  } else if (shape == Notation::Shape::note) {
    const int f = M.NOTE_FOLD;
    out << "<path d=\"M" << r.x << "," << r.y << " H" << r.x + r.w - f << " L" << r.x + r.w << "," << r.y + f << " V" << r.y + r.h << " H"
        << r.x << " Z\"/>";
    out << "<path d=\"M" << r.x + r.w - f << "," << r.y << " V" << r.y + f << " H" << r.x + r.w << "\"/>";
    const auto lines = text::linesOf(n.label);
    for (size_t i = 0; i < lines.size(); ++i) {
      out << "<text x=\"" << r.x + M.PAD_X << "\" y=\"" << r.y + M.PAD_X + 12 + static_cast<int>(i) * M.LINE_H << "\">"
          << text::escapeXml(lines[i]) << "</text>";
    }
  } else if (shape == Notation::Shape::diamond) {  // a square on its corner, its label at the centre (DS-664)
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    out << "<polygon points=\"" << cx << "," << r.y << " " << r.x + r.w << "," << cy << " " << cx << "," << r.y + r.h << " " << r.x << ","
        << cy << "\"/>";
    out << "<text class=\"pr-header\" x=\"" << cx << "\" y=\"" << cy + 4 << "\" text-anchor=\"middle\">" << text::escapeXml(n.label)
        << "</text>";
  } else if (shape == Notation::Shape::ring || shape == Notation::Shape::boldRing) {
    // an empty circle, its border thin or thick; no label is written, its title is its tooltip (DS-664)
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    out << "<circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"" << std::min(r.w, r.h) / 2 - 1
        << "\" style=\"fill: none; stroke: var(--pr-text); stroke-width: " << (shape == Notation::Shape::ring ? "1.5" : "3.5") << "\"/>";
  } else if (shape == Notation::Shape::start || shape == Notation::Shape::end) {
    // where a machine starts, UML's filled dot; where it ends, a bullseye (DS-442). Their colour is the text's token
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    if (shape == Notation::Shape::start) {
      out << "<circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"7\" style=\"fill: var(--pr-text)\"/>";
    } else {
      out << "<circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"9\" style=\"fill: none; stroke: var(--pr-text); stroke-width: 1.5\"/>"
          << "<circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"5\" style=\"fill: var(--pr-text)\"/>";
    }
  } else {
    // a state is a capsule: round ends, no head band and no badge (DS-442); a box keeps its corners and its band
    const bool state = shape == Notation::Shape::capsule;
    const int rad = state ? (n.sections.empty() ? r.h / 2 : 10) : 4;
    out << "<rect x=\"" << r.x << "\" y=\"" << r.y << "\" width=\"" << r.w << "\" height=\"" << r.h << "\" rx=\"" << rad << "\"/>";
    int ty = r.y + M.PAD_X + 12;
    const int bandH = n.sections.empty() ? r.h : M.PAD_X + 12 + (n.stereotype.empty() ? 0 : M.LINE_H) + M.SECTION_GAP + 6;
    if (!state) {
      // the head band sits half the outline's width inside it, so its fill never covers the outline (DS-860): the
      // outline is 1 px in every palette, and a half is written with one decimal, exact at any size
      const auto half = [](int v, int towards) {
        std::ostringstream at;
        at << std::fixed << std::setprecision(1) << v + 0.5 * towards;
        return at.str();
      };
      const int in = rad - 1;  // the corner's radius, inside the outline
      const std::string arc = " A" + std::to_string(in) + ".5," + std::to_string(in) + ".5 0 0 1 ";
      out << "<path class=\"pr-head\" d=\"M" << r.x + rad << "," << half(r.y, 1) << " H" << r.x + r.w - rad << arc
          << half(r.x + r.w, -1) << "," << r.y + rad;
      if (bandH < r.h) {  // a band over compartments: its bottom is the line above them
        out << " V" << r.y + bandH << " H" << half(r.x, 1);
      } else {  // a band that is the whole box: inside the bottom too, with the outline's round corners
        out << " V" << r.y + r.h - rad << arc << r.x + r.w - rad << "," << half(r.y + r.h, -1) << " H" << r.x + rad << arc
            << half(r.x, 1) << "," << r.y + r.h - rad;
      }
      out << " V" << r.y + rad << arc << r.x + rad << "," << half(r.y, 1) << " Z\"/>";
    }
    if (!n.stereotype.empty()) {
      out << "<text class=\"pr-stereo\" x=\"" << r.x + M.PAD_X << "\" y=\"" << ty - 2 << "\">"
          << text::escapeXml("\xC2\xAB" + n.stereotype + "\xC2\xBB") << "</text>";
      ty += M.LINE_H;
    }
    if (state && !notation_.isBadged(n.kind)) {  // its name in the middle, as the capsule is drawn round it
      out << "<text class=\"pr-header\" x=\"" << r.x + r.w / 2 << "\" y=\"" << ty << "\" text-anchor=\"middle\">"
          << text::escapeXml(n.label) << "</text>";
    } else {  // a box, or a capsule its notation badges (DS-524): its badge, when its letter is one, then its name
      const std::string letter = notation_.badgeOf(n.classifier, n.abstract.value_or(false));
      if (!letter.empty()) {
        out << "<circle class=\"pr-badge\" cx=\"" << r.x + M.PAD_X + 7 << "\" cy=\"" << ty - 4 << "\" r=\"7\"/>";
        out << "<text class=\"pr-badge-text\" x=\"" << r.x + M.PAD_X + 7 << "\" y=\"" << ty - 0.5 << "\" text-anchor=\"middle\">"
            << text::escapeXml(letter) << "</text>";
      }
      out << "<text class=\"pr-header\" x=\"" << r.x + M.PAD_X + (letter.empty() ? 0 : M.BADGE_W) << "\" y=\"" << ty << "\">"
          << text::escapeXml(n.label) << "</text>";
    }
    ty += M.LINE_H;
    for (size_t s = 0; s < n.sections.size(); ++s) {
      const auto& section = n.sections[s];
      const int sepY = ty - M.LINE_H + M.SECTION_GAP + 6;
      out << "<line class=\"pr-sep\" x1=\"" << r.x << "\" y1=\"" << sepY << "\" x2=\"" << r.x + r.w << "\" y2=\"" << sepY << "\"/>";
      ty += M.SECTION_GAP;
      // what a closed box offers, all of one kind: each name with the badge a box of its own would carry (DS-244)
      const std::string offered = s < n.sectionKinds.size() && !notation_.holdsMembers(n.sectionKinds[s]) ? n.sectionKinds[s] : "";
      for (const auto& line : section) {
        if (!offered.empty()) {
          out << "<g class=\"pr-offered " << notation_.classifierClassOf(offered) << "\"><circle class=\"pr-badge\" cx=\"" << r.x + M.PAD_X + 6
              << "\" cy=\"" << ty - 4 << "\" r=\"6\"/><text class=\"pr-badge-text\" x=\"" << r.x + M.PAD_X + 6 << "\" y=\"" << ty - 1
              << "\" text-anchor=\"middle\">" << text::escapeXml(notation_.badgeOf(offered, false)) << "</text></g>";
          out << "<text x=\"" << r.x + M.PAD_X + M.BADGE_W << "\" y=\"" << ty << "\">" << text::escapeXml(line) << "</text>";
          ty += M.LINE_H;
          continue;
        }
        // only class members are tokenised; an artefact's title is prose and stays plain
        const auto marked = n.sectionKinds.empty() ? std::make_pair(std::string(), text::escapeXml(line)) : memberMarkup(line);
        if (!marked.first.empty()) {
          out << "<circle class=\"pr-vis pr-vis-" << marked.first << "\" cx=\"" << r.x + M.PAD_X + 4 << "\" cy=\"" << ty - 4
              << "\" r=\"3.5\"/>";
        }
        out << "<text x=\"" << r.x + M.PAD_X + (marked.first.empty() ? 0 : M.DOT_W) << "\" y=\"" << ty << "\">" << marked.second
            << "</text>";
        ty += M.LINE_H;
      }
    }
  }
  out << "</g>";
  const std::string g = out.str();
  return n.href.empty() ? g : "<a href=\"" + text::escapeXml(n.href) + "\" class=\"pr-link\">" + g + "</a>";
}

EdgeMarkup Svg::emitEdge(const IrEdge& e, const Route& route, const std::string& px, const std::optional<Point>& spot) const {
  std::vector<Point> points = route.points;
  const Notation::Edge& style = notation_.edgeOf(e.kind);
  // a tip that sits on the source (the whole): draw from the other end so the end marker lands there
  if (style.atSource) std::reverse(points.begin(), points.end());
  std::string d;
  if (route.curve && points.size() > 2) {
    // a smooth curve through every point (DS-443): Catmull-Rom, each stretch a cubic Bezier, the ends held
    d = "M" + num(points[0].x) + "," + num(points[0].y);
    for (size_t i = 0; i + 1 < points.size(); ++i) {
      const Point& p0 = points[i == 0 ? 0 : i - 1];
      const Point& p1 = points[i];
      const Point& p2 = points[i + 1];
      const Point& p3 = points[i + 2 < points.size() ? i + 2 : i + 1];
      d += " C" + num(p1.x + (p2.x - p0.x) / 6) + "," + num(p1.y + (p2.y - p0.y) / 6) + " " + num(p2.x - (p3.x - p1.x) / 6) + "," +
           num(p2.y - (p3.y - p1.y) / 6) + " " + num(p2.x) + "," + num(p2.y);
    }
  } else {
    for (size_t i = 0; i < points.size(); ++i) d += (i == 0 ? "M" : " L") + num(points[i].x) + "," + num(points[i].y);
  }
  const std::string marker = markerOf(style.svg);
  std::string markerAttr = marker.empty() ? "" : " marker-end=\"url(#" + px + marker + ")\"";
  // a tip at each end: the one at the source points out of it, its marker turned round (DS-524)
  if (style.bothEnds && !marker.empty()) markerAttr = " marker-start=\"url(#" + px + marker + "-start)\"" + markerAttr;
  EdgeMarkup out;
  if (!e.label.empty() && route.label) {  // where the router put it: on the curve, clear of the boxes (DS-443)
    // on the outer side of its curve: a label left of the line between the ends grows to the left, away from it
    const bool left = !points.empty() && route.label->x * 2 < points.front().x + points.back().x;
    const int x = route.label->x + (left ? -6 : 6);
    const int y = route.label->y - 4;
    const auto lines = text::linesOf(e.label);
    std::string rows;
    for (size_t i = 0; i < lines.size(); ++i)
      rows += "<tspan x=\"" + num(x) + "\" dy=\"" + num(i == 0 ? 0 : 14) + "\">" + text::escapeXml(lines[i]) + "</tspan>";
    out.label = "<text class=\"pr-edge-label\"" + std::string(left ? " text-anchor=\"end\"" : "") + " x=\"" + num(x) + "\" y=\"" + num(y) +
                "\">" + (lines.size() == 1 ? text::escapeXml(e.label) : rows) + "</text>";
    const int w = labelWidth(lines);
    out.labelBox = Rect{left ? x - w - 3 : x - 3, y - 11, w + 6, 14 * static_cast<int>(lines.size())};
    out.hasLabel = true;
  } else if (!e.label.empty() && points.size() >= 2) {
    const Point at = spot ? *spot : besideTheMiddle(points, e.from == e.to);  // clear of the boxes (DS-868)
    const int x = at.x, y = at.y;
    const auto lines = text::linesOf(e.label);
    std::string rows;
    for (size_t i = 0; i < lines.size(); ++i)
      rows += "<tspan x=\"" + num(x) + "\" dy=\"" + num(i == 0 ? 0 : 14) + "\">" + text::escapeXml(lines[i]) + "</tspan>";
    out.label = "<text class=\"pr-edge-label\" x=\"" + num(x) + "\" y=\"" + num(y) + "\">" +
                (lines.size() == 1 ? text::escapeXml(e.label) : rows) + "</text>";
    out.labelBox = Rect{x - 3, y - 11, labelWidth(lines) + 6, 14 * static_cast<int>(lines.size())};
    out.hasLabel = true;
  }
  out.path = "<g class=\"pr-edge-group\" data-from=\"" + text::escapeXml(e.from) + "\" data-to=\"" + text::escapeXml(e.to) + "\"" +
             dataAttrs(e.refs) + ">" + (e.title.empty() ? "" : "<title>" + text::escapeXml(e.title) + "</title>") +
             "<path class=\"pr-edge-hit\" d=\"" + d + "\"/><path class=\"pr-edge pr-edge-" + e.kind + "\" d=\"" + d + "\"" +
             markerAttr + "/></g>";
  if (!e.href.empty()) out.path = "<a href=\"" + text::escapeXml(e.href) + "\" class=\"pr-link\">" + out.path + "</a>";
  return out;
}

std::string Svg::dataAttrs(const std::map<std::string, std::string>& refs) {
  std::string out;
  for (const auto& r : refs) out += " data-ref-" + r.first + "=\"" + text::escapeXml(r.second) + "\"";
  return out;
}

std::string Svg::sequenceSvg(const Figure& figure) const {
  const IrDocument& doc = figure.document();
  const SequenceLayout& s = *figure.sequence;
  const Metrics& M = metrics_;
  const std::string& style = style_;
  if (!sequence_.second.empty()) throw std::logic_error(sequence_.second);
  const std::string& sequenceStyle = sequence_.first;
  const int HEAD_H = s.headHeight, MARGIN = s.margin, SELF_W = s.selfWidth, FRAME_HEAD = 22;
  const std::vector<Lane>& lanes = s.lanes;
  const std::map<std::string, size_t>& laneOf = s.laneOf;
  const std::vector<const IrEdge*>& messages = s.messages;
  const std::string px = idPrefix(doc.title);
  const std::string rootId = px + "root";
  if (lanes.empty()) {
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 320 40\" width=\"320\" height=\"40\" class=\"pr-diagram\" "
           "role=\"img\"><style>" +
           style + "</style><text x=\"10\" y=\"25\">" + text::escapeXml(doc.notice.empty() ? "Nothing to draw." : doc.notice) +
           "</text></svg>\n";
  }
  const int width = s.width, bottomY = s.height;

  // ---- emission
  std::ostringstream out;
  // the canvas holds every frame it draws (DS-863): a frame nested round the first lane reaches left of the lanes, and
  // a frame's tag and condition may reach past the last
  // a frame's condition in the lines it is written on, its kind left out: the kind is in the frame's tab (DS-904)
  const auto conditionLines = [](const SequenceFrame& f) {
    const std::string& kind = f.node->classifier;
    std::vector<std::string> lines = f.labelLines.empty() ? std::vector<std::string>{f.node->label} : f.labelLines;
    if (lines[0].rfind(kind + " ", 0) == 0)
      lines[0] = lines[0].substr(kind.size() + 1);
    else if (lines.size() > 1 && lines[0] == kind)
      lines.erase(lines.begin());
    return lines;
  };
  int left = 0, right = width;
  for (const SequenceFrame& f : s.frames) {
    const std::string& kind = f.node->classifier;
    std::size_t widest = 0;
    for (const std::string& l : conditionLines(f)) widest = std::max(widest, text::characters(l));
    const int tabW = static_cast<int>(kind.size()) * 7 + 16;
    left = std::min(left, f.left - 1);
    right = std::max({right, f.right + 1, f.left + tabW + 10 + static_cast<int>(widest) * M.CHAR_W});
    for (const SequenceDivider& d : f.dividers)  // "[else]" or "[a branch's condition]", written from the frame's left
      right = std::max(right, f.left + 8 + static_cast<int>(text::characters(d.label) + 2) * M.CHAR_W);
  }
  const int vx = left, vy = 0, vw = right - left, vh = bottomY;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" id=\"" << rootId << "\" viewBox=\"" << vx << " " << vy << " " << vw << " " << vh
      << "\" data-viewbox=\"" << vx << " " << vy << " " << vw << " " << vh << "\" width=\"" << vw << "\" height=\"" << vh
      << "\" style=\"max-width:100%;height:auto\" class=\"pr-diagram pr-sequence\" role=\"img\">\n";
  if (!doc.title.empty()) out << "<title>" << text::escapeXml(doc.title) << "</title>\n";
  out << "<style>" << style << sequenceStyle << "</style>\n<defs>" << markers(px) << "  <marker id=\"" << px
      << "msg\" viewBox=\"0 0 12 12\" refX=\"11\" refY=\"6\" markerWidth=\"11\" markerHeight=\"11\" orient=\"auto\"><path "
         "class=\"pr-filled\" d=\"M1,1 L11,6 L1,11 Z\"/></marker>\n</defs>\n";
  // a frame: under everything, or a closed one over the lifelines, filled as a head is so they do not run through it
  const auto frame = [&](const SequenceFrame& f) {
    const std::string kind = f.node->classifier;
    std::string condition = f.node->label;
    if (condition.rfind(kind + " ", 0) == 0) condition = condition.substr(kind.size() + 1);
    out << "<g class=\"pr-frame pr-frame-" << text::escapeXml(kind) << "\" data-id=\"" << text::escapeXml(f.node->id) << "\" data-first=\""
        << f.first << "\" data-last=\"" << f.last << "\" data-top=\"" << f.top << "\" data-bottom=\"" << f.bottom
        << "\" transform=\"translate(0," << f.top << ")\">";
    out << "<title>" << text::escapeXml(kind + ": " + condition) << "</title>";
    out << "<rect x=\"" << f.left << "\" y=\"0\" width=\"" << f.right - f.left << "\" height=\"" << f.bottom - f.top << "\" rx=\"3\""
        << (f.closed ? " style=\"fill:var(--pr-box-fill)\"" : "") << "/>";
    const int tabW = static_cast<int>(kind.size()) * 7 + 16;
    out << "<path class=\"pr-frame-tab\" d=\"M" << f.left << ",0 H" << f.left + tabW << " V" << FRAME_HEAD - 6 << " L" << f.left + tabW - 6
        << "," << FRAME_HEAD << " H" << f.left << " Z\"/>";
    out << "<text class=\"pr-frame-label\" x=\"" << f.left + 8 << "\" y=\"" << FRAME_HEAD - 7 << "\">" << text::escapeXml(kind)
        << "</text>";
    const std::vector<std::string> said = conditionLines(f);
    // a closed frame's label is in its body, centred, its last line on its row's line (DS-1024)
    const int bodyY = f.closed ? s.rows[f.first].line - f.top + 4 - static_cast<int>(said.size() - 1) * 14 : 0;
    for (std::size_t l = 0; l < said.size(); ++l) {  // more lines than one go down from the first, under the tab's height
      if (f.closed)
        out << "<text class=\"pr-frame-cond\" x=\"" << (f.left + f.right) / 2 << "\" y=\"" << bodyY + static_cast<int>(l) * 14
            << "\" text-anchor=\"middle\">" << text::escapeXml(said[l]) << "</text>";
      else
        out << "<text class=\"pr-frame-cond\" x=\"" << f.left + tabW + 10 << "\" y=\"" << FRAME_HEAD - 7 + static_cast<int>(l) * 14 << "\">"
            << text::escapeXml(said[l]) << "</text>";
    }
    for (const SequenceDivider& d : f.dividers) {
      const int dy = d.y;  // in the lead reserved above its row
      out << "<line class=\"pr-frame-divider\" data-divider-row=\"" << d.row << "\" data-y=\"" << dy << "\" x1=\"" << f.left << "\" y1=\""
          << dy - f.top << "\" x2=\"" << f.right << "\" y2=\"" << dy - f.top << "\"/>";
      out << "<text class=\"pr-frame-cond\" data-divider-row=\"" << d.row << "\" data-y=\"" << dy + 9 << "\" x=\"" << f.left + 8 << "\" y=\""
          << dy - f.top + 13 << "\">[" << text::escapeXml(d.label) << "]</text>";
    }
    out << "</g>\n";
  };
  for (const SequenceFrame& f : s.frames)
    if (!f.closed) frame(f);
  // lifelines
  for (const Lane& l : lanes) {
    const IrNode& n = *l.node;
    const int hx = l.cx - l.headW / 2, hy = MARGIN;
    out << "<g class=\"pr-lifeline" << (notation_.isActor(n.classifier) ? " pr-actor" : "") << "\" data-id=\"" << text::escapeXml(n.id) << "\""
        << dataAttrs(n.refs) << ">";
    if (!n.title.empty()) out << "<title>" << text::escapeXml(n.title) << "</title>";
    out << "<line class=\"pr-lifeline-line\" x1=\"" << l.cx << "\" y1=\"" << hy + HEAD_H << "\" x2=\"" << l.cx << "\" y2=\"" << bottomY - 10
        << "\" data-y2=\"" << bottomY - 10 << "\"/>";
    std::string head;
    if (notation_.isActor(n.classifier)) {
      const int cx = l.cx, top = hy;
      head = "<g class=\"pr-lifeline-head\"><circle cx=\"" + num(cx) + "\" cy=\"" + num(top + 6) + "\" r=\"5\"/><path d=\"M" + num(cx) +
             "," + num(top + 11) + " V" + num(top + 22) + " M" + num(cx - 8) + "," + num(top + 15) + " H" + num(cx + 8) + " M" + num(cx) +
             "," + num(top + 22) + " L" + num(cx - 7) + "," + num(top + 32) + " M" + num(cx) + "," + num(top + 22) + " L" + num(cx + 7) +
             "," + num(top + 32) + "\"/>" + "<text class=\"pr-header\" x=\"" + num(cx) + "\" y=\"" + num(top + HEAD_H + 10) +
             "\" text-anchor=\"middle\" font-size=\"11\">" + text::escapeXml(n.label) + "</text></g>";
    } else {
      head = "<g class=\"pr-lifeline-head\"><rect x=\"" + num(hx) + "\" y=\"" + num(hy) + "\" width=\"" + num(l.headW) + "\" height=\"" +
             num(HEAD_H) + "\" rx=\"4\"/><text class=\"pr-header\" x=\"" + num(l.cx) + "\" y=\"" + num(hy + 24) +
             "\" text-anchor=\"middle\">" + text::escapeXml(n.label) + "</text></g>";
    }
    out << (n.href.empty() ? head : "<a href=\"" + text::escapeXml(n.href) + "\" class=\"pr-link\">" + head + "</a>") << "</g>\n";
  }
  // a closed frame over the lifelines, after an empty row of its own the script moves it by, as it moves a message's
  for (const SequenceFrame& f : s.frames) {
    if (!f.closed) continue;
    out << "<g class=\"pr-row pr-ref-row\" data-row=\"" << f.first << "\" data-y=\"" << s.rows[f.first].top << "\" data-h=\""
        << s.rows[f.first].bottom - s.rows[f.first].top << "\"></g>\n";
    frame(f);
  }
  // rows: one group per message, positioned at its absolute y, movable by the script
  for (std::size_t at = 0; at < messages.size(); ++at) {
    const IrEdge* m = messages[at];
    const int r = m->order;
    const Lane& a = lanes[laneOf.at(m->from)];
    const Lane& b = lanes[laneOf.at(m->to)];
    const int ly = s.rows[r].line;
    const bool self = m->from == m->to;
    std::string classes = std::string("pr-row pr-msg-group") + (self ? " pr-msg-self" : "") + (m->dashed ? " pr-msg-return" : "");
    out << "<g class=\"" << classes << "\" data-row=\"" << r << "\" data-y=\"" << s.rows[r].top << "\" data-h=\""
        << s.rows[r].bottom - s.rows[r].top << "\" data-from=\"" << text::escapeXml(m->from) << "\" data-to=\"" << text::escapeXml(m->to)
        << "\"" << dataAttrs(m->refs) << ">";
    std::string body;
    if (!m->title.empty()) body += "<title>" + text::escapeXml(m->title) + "</title>";
    std::string d;
    if (self) {
      d = "M" + num(a.cx) + "," + num(ly) + " H" + num(a.cx + SELF_W) + " V" + num(ly + 16) + " H" + num(a.cx + 3);
    } else {
      const int dir = b.cx > a.cx ? -1 : 1;
      d = "M" + num(a.cx) + "," + num(ly) + " L" + num(b.cx + dir * 2) + "," + num(ly);
    }
    body += "<path class=\"pr-edge-hit\" d=\"" + d + "\"/>";
    body += "<path class=\"pr-msg" + std::string(m->dashed ? " pr-msg-dashed" : "") + "\" d=\"" + d + "\" marker-end=\"url(#" + px +
            (m->dashed ? "arrow" : "msg") + ")\"/>";
    // the label in the lines the composer gave it: down from the loop's top, or up from just over the arrow (DS-852)
    const std::vector<std::string> lines = at < s.labelLines.size() ? s.labelLines[at] : std::vector<std::string>{m->label};
    const int count = static_cast<int>(lines.size());
    std::size_t widest = 0;
    for (std::size_t l = 0; l < lines.size(); ++l) {
      widest = std::max(widest, text::characters(lines[l]));
      const int y = self ? ly + 12 + static_cast<int>(l) * 14 : ly - 5 - (count - 1 - static_cast<int>(l)) * 14;
      body += "<text class=\"pr-msg-label\" x=\"" + num(self ? a.cx + SELF_W + 6 : (a.cx + b.cx) / 2) + "\" y=\"" + num(y) + "\">" +
              text::escapeXml(lines[l]) + "</text>";
    }
    if (m->refs.count("span")) {
      const int tx = self ? a.cx + SELF_W + 6 + static_cast<int>(widest) * M.CHAR_W + 6
                          : (a.cx + b.cx) / 2 + static_cast<int>(widest) * 4 + 8;
      const int ty = self ? ly + 12 : ly - 5;
      body += "<text class=\"pr-toggle pr-toggle-open\" x=\"" + num(tx) + "\" y=\"" + num(ty) + "\">\xE2\x96\xBE fold</text>";
      body += "<text class=\"pr-toggle pr-toggle-closed\" x=\"" + num(tx) + "\" y=\"" + num(ty) + "\">\xE2\x96\xB8 unfold</text>";
    }
    out << (m->href.empty() ? body : "<a href=\"" + text::escapeXml(m->href) + "\" class=\"pr-link\">" + body + "</a>") << "</g>\n";
  }
  if (!doc.notice.empty())
    out << "<text class=\"pr-notice\" x=\"" << MARGIN << "\" y=\"" << bottomY - 4 << "\">" << text::escapeXml(doc.notice) << "</text>\n";
  std::string script = kSeqScript;
  const std::string marker = "%ROOT%";
  script.replace(script.find(marker), marker.size(), rootId);
  out << "<script><![CDATA[" << script << "]]></script>\n</svg>\n";
  return out.str();
}

/// A drawing that is a table (DS-251): the headings across and down, and each cell drawn by its kind.
std::string Svg::tableSvg(const Figure& figure) const {
  const IrDocument& doc = figure.document();
  const TableLayout& L = *figure.table;
  const std::string& style = style_;
  const IrTable& t = *doc.table;  // drawn as a table only when it has one
  const int padX = L.padX, lineH = L.lineHeight, headH = L.headHeight;
  const std::vector<int>& widths = L.columnWidth;
  const std::vector<int>& heights = L.rowHeight;
  const int width = L.width, height = L.height;
  std::ostringstream out;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"-10 -10 " << width + 20 << " " << height + 20 << "\" width=\"" << width + 20
      << "\" height=\"" << height + 20 << "\" style=\"max-width:100%;height:auto\" class=\"pr-diagram\" role=\"img\">\n";
  if (!doc.title.empty()) out << "<title>" << text::escapeXml(doc.title) << "</title>\n";
  out << "<style>" << style
      << "\n  .pr-diagram .pr-cell rect { fill: var(--pr-box-fill); stroke: var(--pr-stroke); stroke-width: 1; }"
         "\n  .pr-diagram .pr-cell-head rect { fill: var(--pr-head-class); }"
         "\n  .pr-diagram .pr-cell-head text, .pr-diagram .pr-cell-jump text { font-weight: 600; }"
         "\n  .pr-diagram .pr-cell-against rect { stroke: var(--pr-removed); stroke-width: 2; }"
         "\n  .pr-diagram .pr-cell-against text { fill: var(--pr-removed); font-weight: 600; }"
      << "</style>\n";
  const auto cell = [&](int x, int y, int w, int h, const std::vector<std::string>& written, const std::string& kind,
                        const std::string& title, bool centred) {
    out << "<g class=\"pr-cell pr-cell-" << kind << "\">";
    if (!title.empty()) out << "<title>" << text::escapeXml(title) << "</title>";
    out << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << w << "\" height=\"" << h << "\"/>";
    const int first = y + h / 2 + 4 - (static_cast<int>(written.size()) - 1) * lineH / 2;
    for (std::size_t l = 0; l < written.size(); ++l)
      out << "<text x=\"" << (centred ? x + w / 2 : x + padX) << "\" y=\"" << first + static_cast<int>(l) * lineH << "\""
          << (centred ? " text-anchor=\"middle\"" : "") << ">" << text::escapeXml(written[l]) << "</text>";
    out << "</g>\n";
  };
  int x = 0;
  cell(x, 0, widths[0], headH, L.corner, "head", "", false);
  x += widths[0];
  for (std::size_t c = 0; c < t.columns.size(); ++c) {
    cell(x, 0, widths[c + 1], headH, L.headings[c], "head", "", true);
    x += widths[c + 1];
  }
  int y = headH;
  for (std::size_t r = 0; r < t.rows.size(); ++r) {
    // a row that stands for one thing carries its identity, as a box does: what lights the identity lights the row (DS-921)
    const bool named = !t.rows[r].id.empty();
    if (named) out << "<g class=\"pr-row\" data-id=\"" << text::escapeXml(t.rows[r].id) << "\">\n";
    cell(0, y, widths[0], heights[r], L.labels[r], "head", t.rows[r].title, false);
    x = widths[0];
    for (std::size_t c = 0; c < t.columns.size() && c < t.rows[r].cells.size(); ++c) {
      const IrCell& it = t.rows[r].cells[c];
      cell(x, y, widths[c + 1], heights[r], L.cells[r][c], it.kind, it.title, L.cells[r][c].size() == 1);
      x += widths[c + 1];
    }
    if (named) out << "</g>\n";
    y += heights[r];
  }
  out << "</svg>\n";
  return out.str();
}

/// Several drawings in one (DS-245): each keeps its own drawing and is placed beside the last, or under it when
/// the width asked for does not hold them side by side. Each is a nested svg that says which part it is.
std::string Svg::besideEachOther(const std::vector<std::pair<std::string, std::string>>& drawings, int maxWidth) {
  static const std::regex size(R"re(width="([0-9.]+)" height="([0-9.]+)")re");
  const int gap = 32;
  std::vector<std::pair<double, double>> sizes;
  double all = 0;
  for (const auto& drawing : drawings) {
    std::smatch m;
    const std::string head = drawing.second.substr(0, drawing.second.find('>'));
    sizes.push_back(std::regex_search(head, m, size) ? std::make_pair(std::stod(m[1].str()), std::stod(m[2].str()))
                                                     : std::make_pair(0.0, 0.0));
    all += sizes.back().first + (all > 0 ? gap : 0);
  }
  const bool under = maxWidth > 0 && all > maxWidth;
  double width = 0, height = 0;
  std::string inside;
  for (size_t i = 0; i < drawings.size(); ++i) {
    const double x = under || width == 0 ? 0 : width + gap, y = under && height > 0 ? height + gap : 0;
    std::string placed = drawings[i].second;
    placed.insert(placed.find("<svg ") + 5, "x=\"" + num(x) + "\" y=\"" + num(y) + "\" data-part=\"" + drawings[i].first + "\" ");
    inside += placed;
    width = under ? std::max(width, sizes[i].first) : x + sizes[i].first;
    height = under ? y + sizes[i].second : std::max(height, sizes[i].second);
  }
  std::ostringstream out;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << num(width) << " " << num(height) << "\" width=\"" << num(width)
      << "\" height=\"" << num(height) << "\" class=\"pr-parts\">" << inside << "</svg>";
  return out.str();
}

Svg::Svg(const theme::Theme& theme, const Notation& notation)
    : metrics_(Metrics::svg(theme.measures(theme::Sink::svg))),
      notation_(notation),
      style_(theme::ThemeWriterFactory::of().at("svg")->write(theme)),
      sequence_(sequenceStyleOf(theme)) {}

std::pair<std::string, std::string> Svg::sequenceStyleOf(const theme::Theme& theme) {
  try {
    return {theme::ThemeWriterFactory::of().at("sequence")->write(theme), ""};
  } catch (const std::logic_error& e) {
    return {"", e.what()};
  }
}

std::string Svg::render(const IrDocument& doc, int maxWidth) const {
  if (doc.drawnAsTable()) return draw(ComposerFactory::of("table", "svg", metrics_, notation_)->compose(doc, maxWidth));
  if (!doc.parts.empty()) {
    std::vector<std::pair<std::string, std::string>> drawings;
    for (const auto& name : doc.parts) drawings.push_back({name, render(doc.part(name), maxWidth)});
    return besideEachOther(drawings, maxWidth);
  }
  for (const auto& n : doc.nodes) {
    if (notation_.isLane(n.kind)) return draw(ComposerFactory::of("sequence", "svg", metrics_, notation_)->compose(doc, maxWidth));
  }
  return draw(ComposerFactory::of("boxes", "svg", metrics_, notation_)->compose(doc, maxWidth));
}

std::string Svg::draw(const Figure& figure) const {
  if (figure.sequence) return sequenceSvg(figure);
  if (figure.table) return tableSvg(figure);
  const IrDocument& doc = figure.document();
  const LayoutResult& lay = figure.layout;
  const Metrics& M = metrics_;
  int minX = std::numeric_limits<int>::max(), minY = minX, maxX = std::numeric_limits<int>::min(), maxY = maxX;
  auto extend = [&](int x, int y) {
    minX = std::min(minX, x);
    minY = std::min(minY, y);
    maxX = std::max(maxX, x);
    maxY = std::max(maxY, y);
  };
  for (const auto& p : lay.placed) {
    extend(p.rect.x, p.rect.y);
    extend(p.rect.x + p.rect.w, p.rect.y + p.rect.h);
  }
  // where each label the router left unplaced goes, clear of the boxes and of the labels placed before it (DS-868);
  // a loop's stays beside its middle, beyond it
  LabelMetrics written;
  written.charW = M.CHAR_W, written.lineH = 14, written.ascent = 12, written.pad = 2, written.gap = 6;
  written.liftLevel = 4, written.liftUpright = 4, written.drop = 14;
  const LabelSpot labelSpot(written);
  std::vector<Rect> boxes, taken, borders;
  for (const auto& p : lay.placed) (notation_.isFrame(p.node->kind) ? borders : boxes).push_back(p.rect);
  std::map<size_t, Point> spots;
  for (size_t i = 0; i < doc.edges.size(); ++i) {
    const auto r = lay.routes.find(i);
    const IrEdge& e = doc.edges[i];
    if (r == lay.routes.end() || r->second.label || e.label.empty() || e.from == e.to || r->second.points.size() < 2) continue;
    std::vector<Point> points = r->second.points;
    if (notation_.edgeOf(e.kind).atSource) std::reverse(points.begin(), points.end());  // as emitEdge draws it
    const auto lines = text::linesOf(e.label);
    const LabelPlace place = labelSpot.find({besideTheMiddle(points, false), false}, points, lines, boxes, taken, borders);
    spots[i] = place.at;
    taken.push_back(labelSpot.boxOf(place, lines));
  }
  for (const auto& r : lay.routes) {
    for (const auto& pt : r.second.points) extend(pt.x, pt.y);
    if (r.second.label && r.first < doc.edges.size()) {  // a label the router placed, a loop's beside its box (DS-443)
      int widest = 0;
      const auto lines = text::linesOf(doc.edges[r.first].label);
      for (const auto& l : lines) widest = std::max(widest, static_cast<int>(text::characters(l)) * M.CHAR_W);
      const auto& pts = r.second.points;
      const bool left = !pts.empty() && r.second.label->x * 2 < pts.front().x + pts.back().x;  // as emitEdge sets it
      extend(r.second.label->x + (left ? -6 - widest : 6 + widest), r.second.label->y - 16);
      extend(r.second.label->x, r.second.label->y + 14 * static_cast<int>(lines.size()));
    } else if (spots.count(r.first)) {  // a label set clear of the boxes, and the canvas holds it (DS-868)
      const Rect box = labelSpot.boxOf({spots.at(r.first), false}, text::linesOf(doc.edges[r.first].label));
      extend(box.x, box.y);
      extend(box.x + box.w, box.y + box.h);
    } else if (r.first < doc.edges.size() && !doc.edges[r.first].label.empty() && r.second.points.size() >= 2) {
      // a label the router left unplaced is drawn beside the middle of the longest segment, and the canvas holds it (DS-863)
      const Point at = besideTheMiddle(r.second.points, doc.edges[r.first].from == doc.edges[r.first].to);
      const auto lines = text::linesOf(doc.edges[r.first].label);
      int widest = 0;
      for (const auto& l : lines) widest = std::max(widest, static_cast<int>(text::characters(l)) * M.CHAR_W);
      extend(at.x + widest, at.y - 12);
      extend(at.x, at.y + 4 + 14 * (static_cast<int>(lines.size()) - 1));
    }
  }
  if (lay.placed.empty()) extend(0, 0), extend(10, 10);
  for (const auto& r : lay.routes) {  // the label of a loop stands beyond it
    const IrEdge& e = doc.edges[r.first];
    if (e.from != e.to) continue;
    int far = 0, low = 0;
    std::size_t wide = 0;
    for (const auto& pt : r.second.points) far = std::max(far, pt.x), low = std::max(low, pt.y);
    for (const auto& line : text::linesOf(e.label)) wide = std::max(wide, text::characters(line));
    if (wide > 0) extend(far + 6 + static_cast<int>(wide) * M.CHAR_W, low);
  }
  if (figure.canvas) {  // the frame the caller gives, whatever this drawing holds: a pair drawn alike (DS-549)
    minX = figure.canvas->x;
    minY = figure.canvas->y;
    maxX = figure.canvas->x + figure.canvas->w;
    maxY = figure.canvas->y + figure.canvas->h;
  }

  const std::string px = idPrefix(doc.title);
  std::vector<std::string> containers, leaves;
  std::map<std::string, const Placed*> byId;
  for (const auto& p : lay.placed) byId[p.node->id] = &p;
  // paint order: outer containers first, then edges, then leaves, then labels
  std::vector<const Placed*> frames;
  for (const auto& p : lay.placed) {
    if (notation_.isFrame(p.node->kind)) frames.push_back(&p);
  }
  std::stable_sort(frames.begin(), frames.end(), [&](const Placed* a, const Placed* b) {
    int da = 0, db = 0;
    for (std::string s = a->node->parent; !s.empty() && byId.count(s); s = byId[s]->node->parent) ++da;
    for (std::string s = b->node->parent; !s.empty() && byId.count(s); s = byId[s]->node->parent) ++db;
    return da < db;
  });
  for (const Placed* f : frames) containers.push_back(emitNode(*f, px));
  // each container's name, drawn over the lines on a patch of the container's colour (DS-891)
  std::vector<std::string> names;
  std::vector<Rect> inside;
  for (const Placed* f : frames) {
    if (notation_.shapeOf(f->node->kind) != Notation::Shape::container) continue;
    const Rect& r = f->rect;
    inside.push_back(r);
    if (f->node->label.empty()) continue;
    names.push_back("<g class=\"pr-container pr-container-name\" data-for=\"" + text::escapeXml(f->node->id) + "\"><rect class=\"pr-label-back pr-on-container\" style=\"fill: var(--pr-container-fill); stroke: none\" x=\"" +
                    num(r.x + 6) + "\" y=\"" + num(r.y + 3) + "\" width=\"" + num(nameWidth(f->node->label) + 8) + "\" height=\"16\" rx=\"2\"/>" +
                    "<text class=\"pr-header\" x=\"" + num(r.x + 10) + "\" y=\"" + num(r.y + 15) + "\">" + text::escapeXml(f->node->label) + "</text></g>");
  }
  for (const auto& p : lay.placed) {
    if (!notation_.isFrame(p.node->kind)) leaves.push_back(emitNode(p, px));
  }
  std::vector<std::string> paths, labels, missing;
  for (size_t i = 0; i < doc.edges.size(); ++i) {
    const auto r = lay.routes.find(i);
    if (r == lay.routes.end()) {
      for (const std::string& end : {doc.edges[i].from, doc.edges[i].to}) {
        if (!byId.count(end) && std::find(missing.begin(), missing.end(), end) == missing.end()) missing.push_back(end);
      }
      continue;
    }
    const auto spot = spots.find(i);
    EdgeMarkup m = emitEdge(doc.edges[i], r->second, px, spot == spots.end() ? std::nullopt : std::optional<Point>(spot->second));
    paths.push_back(m.path);
    if (!m.label.empty()) {  // on a patch of what lies under it, so no line crosses it, nor the gaps between its words (DS-891)
      const Rect& b = m.labelBox;
      const int cx = b.x + b.w / 2, cy = b.y + b.h / 2;
      const bool onContainer = std::any_of(inside.begin(), inside.end(), [&](const Rect& r) { return r.x <= cx && cx <= r.x + r.w && r.y <= cy && cy <= r.y + r.h; });
      labels.push_back("<g class=\"pr-edge-label-group\"><rect class=\"pr-label-back" + std::string(onContainer ? " pr-on-container" : "") +
                       "\" style=\"fill: var(" + std::string(onContainer ? "--pr-container-fill" : "--pr-box-fill") + ")\" x=\"" + num(b.x) +
                       "\" y=\"" + num(b.y) + "\" width=\"" + num(b.w) + "\" height=\"" + num(b.h) + "\" rx=\"2\"/>" + m.label + "</g>");
    }
  }
  std::string notice = doc.notice;
  if (!missing.empty()) {
    std::string names;
    for (size_t i = 0; i < missing.size() && i < 4; ++i) names += (i ? ", " : "") + missing[i];
    if (missing.size() > 4) names += " and " + num(static_cast<int>(missing.size()) - 4) + " more";
    notice += (notice.empty() ? "" : "\n") + std::string("Relations to nodes not in this document: ") + names;
  }
  std::string noticeBlock;
  if (!notice.empty()) {
    const auto lines = text::linesOf(notice);
    size_t width = 0;
    for (const auto& l : lines) width = std::max(width, text::characters(l));
    const int w = static_cast<int>(width) * M.CHAR_W + 2 * M.PAD_X;
    const int h = static_cast<int>(lines.size()) * M.LINE_H + 2 * M.PAD_X - 4;
    const int x = minX;
    const int y = maxY + 2 * M.PAD_X;
    noticeBlock = "<g class=\"pr-notice\"><rect x=\"" + num(x) + "\" y=\"" + num(y) + "\" width=\"" + num(w) + "\" height=\"" + num(h) +
                  "\" rx=\"3\"/>";
    for (size_t i = 0; i < lines.size(); ++i)
      noticeBlock += "<text x=\"" + num(x + M.PAD_X) + "\" y=\"" + num(y + M.PAD_X + 4 + static_cast<int>(i) * M.LINE_H) + "\">" +
                     text::escapeXml(lines[i]) + "</text>";
    noticeBlock += "</g>";
    extend(x + w, y + h);
  }
  const int vx = minX - M.PAD_X, vy = minY - M.PAD_X, vw = maxX + M.PAD_X - vx, vh = maxY + M.PAD_X - vy;
  std::ostringstream out;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"" << vx << " " << vy << " " << vw << " " << vh << "\" width=\"" << vw
      << "\" height=\"" << vh << "\" style=\"max-width:100%;height:auto\" class=\"pr-diagram\" role=\"img\">\n";
  if (!doc.title.empty()) out << "<title>" << text::escapeXml(doc.title) << "</title>\n";
  // the tips turned round for an edge's source, only in a drawing that has an edge with a tip at each end (DS-524)
  bool bothEnds = false;
  for (const auto& e : doc.edges) bothEnds |= notation_.edgeOf(e.kind).bothEnds;
  out << "<style>" << style_ << "</style>\n<defs>" << markers(px) << (bothEnds ? startMarkers(px) : "") << "</defs>\n";
  for (const auto& s : containers) out << s << "\n";
  for (const auto& s : paths) out << s << "\n";
  for (const auto& s : names) out << s << "\n";
  for (const auto& s : leaves) out << s << "\n";
  for (const auto& s : labels) out << s << "\n";
  if (!noticeBlock.empty()) out << noticeBlock << "\n";
  out << "</svg>\n";
  return out.str();
}

}  // namespace render
}  // namespace core
}  // namespace drift
