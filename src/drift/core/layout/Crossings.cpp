#include "drift/core/layout/Crossings.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

namespace drift {
namespace core {
namespace layout {

Crossings::Crossings(const std::map<std::size_t, std::vector<Point>>& routes) {
  for (const auto& [e, pts] : routes) {
    for (std::size_t k = 0; k + 1 < pts.size(); ++k) {
      const Point p = pts[k], q = pts[k + 1];
      if (p.y == q.y && p.x != q.x) flatOf_[e].push_back({p.y, std::min(p.x, q.x), std::max(p.x, q.x), e});
      if (p.x == q.x && p.y != q.y) uprightOf_[e].push_back({p.x, std::min(p.y, q.y), std::max(p.y, q.y), e});
    }
  }
  for (const auto& [e, segments] : flatOf_) flat_.insert(flat_.end(), segments.begin(), segments.end());
  for (const auto& [e, segments] : uprightOf_) upright_.insert(upright_.end(), segments.begin(), segments.end());
  std::sort(flat_.begin(), flat_.end());
  std::sort(upright_.begin(), upright_.end());
}

int Crossings::of(std::size_t e) const {
  using Segment = std::tuple<int, int, int, std::size_t>;
  // the segments of a sorted list whose place lies strictly between lo and hi
  const auto within = [](const std::vector<Segment>& sorted, int lo, int hi) {
    const auto after = [](int at, const Segment& s) { return at < std::get<0>(s); };
    const auto before = [](const Segment& s, int at) { return std::get<0>(s) < at; };
    return std::make_pair(std::upper_bound(sorted.begin(), sorted.end(), lo, after),
                          std::lower_bound(sorted.begin(), sorted.end(), hi, before));
  };
  int n = 0;
  // an upright crosses a flat segment of e only if its x lies strictly within the flat one's span, and the other way
  if (const auto mine = flatOf_.find(e); mine != flatOf_.end())
    for (const auto& [y, x0, x1, edge] : mine->second)
      for (auto [it, end] = within(upright_, x0, x1); it < end; ++it)
        n += std::get<3>(*it) != e && std::get<1>(*it) < y && y < std::get<2>(*it);
  if (const auto mine = uprightOf_.find(e); mine != uprightOf_.end())
    for (const auto& [x, y0, y1, edge] : mine->second)
      for (auto [it, end] = within(flat_, y0, y1); it < end; ++it)
        n += std::get<3>(*it) != e && std::get<1>(*it) < x && x < std::get<2>(*it);
  return n;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
