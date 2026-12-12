#include "drift/core/layout/JogRows.hpp"

#include <algorithm>
#include <numeric>

namespace drift {
namespace core {
namespace layout {

std::vector<int> JogRows::pack(const std::vector<std::pair<int, int>>& spans, int air) {
  std::vector<std::size_t> order(spans.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&spans](std::size_t a, std::size_t b) { return spans[a] < spans[b]; });
  std::vector<int> row(spans.size(), 0);
  std::vector<int> ends;  // the right end of each row's last span
  for (const std::size_t i : order) {
    const auto& span = spans[i];
    std::size_t r = 0;
    while (r < ends.size() && ends[r] + air > span.first) ++r;
    if (r == ends.size()) ends.push_back(span.second);
    else ends[r] = span.second;
    row[i] = static_cast<int>(r);
  }
  return row;
}

std::vector<int> JogRows::directed(const std::vector<JogRun>& runs, int air) {
  std::vector<int> row(runs.size(), 0);
  int offset = 0;
  for (const bool leftwards : {true, false}) {
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < runs.size(); ++i)
      if ((runs[i].upper >= runs[i].lower) == leftwards) order.push_back(i);
    // heading left: by left end; heading right: by right end, the furthest right first
    std::stable_sort(order.begin(), order.end(), [&runs, leftwards](std::size_t a, std::size_t b) {
      return leftwards ? std::make_pair(runs[a].left, runs[a].right) < std::make_pair(runs[b].left, runs[b].right)
                       : std::make_pair(runs[a].right, runs[a].left) > std::make_pair(runs[b].right, runs[b].left);
    });
    std::vector<std::vector<std::size_t>> rows;
    for (const std::size_t i : order) {
      int lowestBusy = -1;
      for (std::size_t r = 0; r < rows.size(); ++r)
        for (const std::size_t m : rows[r])
          if (!(runs[i].right + air <= runs[m].left || runs[m].right + air <= runs[i].left))
            lowestBusy = static_cast<int>(r);
      const std::size_t r = static_cast<std::size_t>(lowestBusy + 1);
      if (r == rows.size()) rows.emplace_back();
      rows[r].push_back(i);
    }
    for (std::size_t r = 0; r < rows.size(); ++r)
      for (const std::size_t m : rows[r]) row[m] = offset + static_cast<int>(r);
    offset += static_cast<int>(rows.size());
  }
  return row;
}

int JogRows::countDirected(const std::vector<JogRun>& runs, int air) {
  const std::vector<int> rows = directed(runs, air);
  return rows.empty() ? 0 : *std::max_element(rows.begin(), rows.end()) + 1;
}

int JogRows::count(const std::vector<std::pair<int, int>>& spans, int air) {
  const std::vector<int> rows = pack(spans, air);
  return rows.empty() ? 0 : *std::max_element(rows.begin(), rows.end()) + 1;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
