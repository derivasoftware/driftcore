#include "drift/core/render/LabelSpot.hpp"

#include <algorithm>
#include <cstdlib>

#include "drift/core/text/Text.hpp"

namespace drift {
namespace core {
namespace render {

LabelSpot::LabelSpot(const LabelMetrics& metrics) : m_(metrics) {}

int LabelSpot::width(const std::vector<std::string>& lines, bool joined) const {
  std::size_t widest = 0;
  if (joined) {
    for (const auto& l : lines) widest += text::characters(l);
    if (lines.size() > 1) widest += 2 * (lines.size() - 1);  // ", " between them
  } else {
    for (const auto& l : lines) widest = std::max(widest, text::characters(l));
  }
  return static_cast<int>(widest) * m_.charW;
}

Rect LabelSpot::boxOf(const LabelPlace& place, const std::vector<std::string>& lines) const {
  const int rows = place.joined ? 1 : static_cast<int>(lines.size());
  return Rect{place.at.x - m_.pad, place.at.y - m_.ascent, width(lines, place.joined) + 2 * m_.pad, m_.lineH * rows};
}

bool LabelSpot::overlaps(const Rect& a, const Rect& b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

bool LabelSpot::within(const Rect& inner, const Rect& outer) {
  return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
         inner.y + inner.h <= outer.y + outer.h;
}

LabelPlace LabelSpot::find(const LabelPlace& first, const std::vector<Point>& points, const std::vector<std::string>& lines,
                           const std::vector<Rect>& boxes, const std::vector<Rect>& taken,
                           const std::vector<Rect>& containers) const {
  std::vector<LabelPlace> spots{first};
  std::vector<std::size_t> order;
  for (std::size_t i = 0; i + 1 < points.size(); ++i) order.push_back(i);
  const auto length = [&](std::size_t i) { return std::abs(points[i + 1].x - points[i].x) + std::abs(points[i + 1].y - points[i].y); };
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return length(a) > length(b); });
  for (const std::size_t i : order) {
    const Point a = points[i], b = points[i + 1];
    const bool upright = a.x == b.x;
    const bool joined = !upright && m_.joinOnLevel;
    const int w = width(lines, joined);
    for (const int quarter : {2, 1, 3}) {
      const Point p{a.x + (b.x - a.x) * quarter / 4, a.y + (b.y - a.y) * quarter / 4};
      if (upright) {
        spots.push_back({Point{p.x + m_.gap, p.y - m_.liftUpright}, false});      // right of it
        spots.push_back({Point{p.x - m_.gap - w, p.y - m_.liftUpright}, false});  // left of it
      } else {
        const int x = m_.centreOnLevel ? p.x - w / 2 : p.x + m_.gap;
        spots.push_back({Point{x, p.y - m_.liftLevel}, joined});  // above it
        spots.push_back({Point{x, p.y + m_.drop}, joined});       // under it
      }
    }
  }
  for (const LabelPlace& spot : spots) {
    const Rect box = boxOf(spot, lines);
    const auto hits = [&](const Rect& r) { return overlaps(box, r); };
    const auto crosses = [&](const Rect& r) { return overlaps(box, r) && !within(box, r); };  // its border (DS-897)
    if (std::none_of(boxes.begin(), boxes.end(), hits) && std::none_of(taken.begin(), taken.end(), hits) &&
        std::none_of(containers.begin(), containers.end(), crosses))
      return spot;
  }
  return first;
}

}  // namespace render
}  // namespace core
}  // namespace drift
