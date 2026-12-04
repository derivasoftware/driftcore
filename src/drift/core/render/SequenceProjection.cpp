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
  // the layout keeps its rows by these numbers: a wrong one is refused here, before it is an index
  std::set<int> rows;
  for (const IrEdge* m : messages_) {
    if (m->order < 0 || static_cast<std::size_t>(m->order) >= doc.edges.size())
      throw std::invalid_argument("a message of a sequence is at row " + std::to_string(m->order) + ", and its document has " +
                                  std::to_string(doc.edges.size()) + " edges");
    rows.insert(m->order);
  }
  const auto atAMessage = [&rows](int row, const char* what) {
    if (rows.count(row) == 0)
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
    graph_.blocks.push_back(b);
  }
}

}  // namespace render
}  // namespace core
}  // namespace drift
