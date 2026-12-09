#include "drift/core/render/SequenceProjection.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

#include "drift/core/text/Text.hpp"

namespace drift {
namespace core {
namespace render {

SequenceProjection::SequenceProjection(const IrDocument& doc, const Notation& notation) {
  std::map<std::string, size_t>& laneOf = laneOf_;
  for (const auto& n : doc.nodes) {
    if (!notation.isLane(n.kind)) continue;
    laneOf[n.id] = lanes_.size();
    lanes_.push_back(&n);
    graph_.lanes.push_back({text::characters(n.label), notation.isActor(n.classifier)});
  }
  for (const auto& e : doc.edges) {
    if (e.kind == "message" && laneOf.count(e.from) && laneOf.count(e.to)) messages_.push_back(&e);
  }
  // the layout keeps its rows by these numbers: a wrong one is refused here, before it is an index. A row is numbered
  // among the document's edges and its closed frames, each of which stands on a row of its own (DS-1024)
  const std::size_t closed = closedCount(doc), bound = doc.edges.size() + closed;
  const std::string has = std::to_string(doc.edges.size()) + " edges" + (closed == 0 ? "" : " and " + std::to_string(closed) + " closed frames");
  std::set<int> rows;
  for (const IrEdge* m : messages_) {
    if (m->order < 0 || static_cast<std::size_t>(m->order) >= bound)
      throw std::invalid_argument("a message of a sequence is at row " + std::to_string(m->order) + ", and its document has " + has);
    rows.insert(m->order);
  }
  // a frame starts, ends and divides at a row that draws something: a message, or a closed frame on its own (DS-1024)
  std::set<int> drawn = closedRows(doc, rows, bound);
  drawn.insert(rows.begin(), rows.end());
  const auto atAMessage = [&drawn](int row, const char* what) {
    if (drawn.count(row) == 0)
      throw std::invalid_argument(std::string(what) + " of a sequence is at row " + std::to_string(row) + ", where it draws no message");
  };
  std::sort(messages_.begin(), messages_.end(), [](const IrEdge* a, const IrEdge* b) { return a->order < b->order; });
  graph_.messages.reserve(messages_.size());
  for (const IrEdge* m : messages_) graph_.messages.push_back({laneOf.at(m->from), laneOf.at(m->to), text::characters(m->label), m->order});
  for (const auto& n : doc.nodes) {
    if (n.kind != "frame" || n.span.first < 0) continue;
    blocks_.push_back(&n);
    atAMessage(n.span.first, "the start of a frame");
    atAMessage(n.span.second, "the end of a frame");
    if (n.span.second < n.span.first) throw std::invalid_argument("a frame of a sequence ends before it starts");
    layout::SequenceBlock b{n.span.first, n.span.second, text::characters(n.classifier), text::characters(n.label), {}, 0};
    for (const auto& d : n.dividers) {
      atAMessage(d.first, "a divider of a frame");
      b.dividers.push_back(d.first);
      b.dividerLength = std::max(b.dividerLength, text::characters(d.second));
    }
    for (const std::string& lane : n.over) b.over.push_back(laneOf.at(lane));
    graph_.blocks.push_back(b);
  }
}

std::size_t SequenceProjection::closedCount(const IrDocument& doc) {
  std::size_t count = 0;
  for (const auto& n : doc.nodes) count += isClosed(n) ? 1 : 0;
  return count;
}

bool SequenceProjection::isClosed(const IrNode& n) { return n.kind == "frame" && !n.over.empty() && n.span.first >= 0; }

std::set<int> SequenceProjection::closedRows(const IrDocument& doc, const std::set<int>& messageRows, std::size_t bound) const {
  std::set<int> closed;
  for (const auto& n : doc.nodes) {
    // a frame with no start is not drawn; one that names its lifelines and no row says what it cannot be (w2:pC, !110)
    if (n.kind == "frame" && !n.over.empty() && n.span.first < 0)
      throw std::invalid_argument("a closed frame of a sequence, over " + n.over.front() + ", names no row");
    if (!isClosed(n)) continue;
    const int row = n.span.first;
    const std::string at = "a closed frame of a sequence, at row " + std::to_string(row);
    if (n.span.second != row) throw std::invalid_argument(at + ", spans more than its own row");
    if (static_cast<std::size_t>(row) >= bound) throw std::invalid_argument(at + ", is past every row its document has");
    if (messageRows.count(row) != 0 || !closed.insert(row).second) throw std::invalid_argument(at + ", shares its row");
    for (const std::string& lane : n.over)
      if (laneOf_.count(lane) == 0) throw std::invalid_argument(at + ", stands over " + lane + ", which is no lifeline of its sequence");
  }
  return closed;
}

}  // namespace render
}  // namespace core
}  // namespace drift
