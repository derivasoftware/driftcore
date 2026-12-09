#include "drift/core/render/SequenceComposer.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/layout/EngineFactory.hpp"
#include "drift/core/layout/SequencePlacement.hpp"
#include "drift/core/layout/SequenceSpacing.hpp"
#include "drift/core/render/SequenceLayout.hpp"
#include "drift/core/render/SequenceProjection.hpp"
#include "drift/core/text/Text.hpp"

namespace drift {
namespace core {
namespace render {

// The sequence projected into the layout's graph and placed by its sequence engine with the sink's measures, its marks
// given the least room they need (DS-464); what each place stands for is read back from the projection, in the same order.
Figure SequenceComposer::compose(const IrDocument& input, int width) const {
  Figure figure;
  figure.source = &input;  // drawn as it is: the layout points into it
  SequenceProjection projection(input, notation_);
  SequenceLayout s;
  if (projection.lanes().empty()) {
    figure.sequence = std::move(s);
    return figure;
  }
  const layout::SequenceSpacing spacing =
      layout::SequenceSpacing::of(metrics_.CHAR_W, metrics_.LINE_H, metrics_.SMALL_W,
                                  {metrics_.SEQ_PAD_LEAST, metrics_.SEQ_HEAD_LEAST, metrics_.SEQ_SELF_LEAST, metrics_.SEQ_FRAME_LEAST});
  const std::unique_ptr<layout::ISequenceEngine> engine = layout::EngineFactory::sequence(spacing);
  layout::SequenceGraph graph = projection.graph();
  std::vector<std::vector<std::string>> lines;
  for (const IrEdge* m : projection.messages()) lines.push_back({m->label});
  std::vector<std::vector<std::string>> frameLines;
  for (const IrNode* b : projection.blocks()) frameLines.push_back({b->label});
  layout::SequencePlacement placed = engine->place(graph);
  // bounded and too wide: the longest labels, a message's or a frame's (DS-904), wrap, a character narrower each time,
  // until the drawing fits or no label can wrap further; a word is never cut. What a long word holds wide no wrap can
  // narrow, so the drawing kept is the first that is as narrow as any wrap made it: no label is wrapped more than that
  // (DS-852)
  std::size_t longest = 0;
  for (const layout::SequenceMessage& m : graph.messages) longest = std::max(longest, m.labelLength);
  for (const layout::SequenceBlock& b : graph.blocks) longest = std::max(longest, b.labelLength);
  if (width > 0 && placed.width > width) {
    layout::SequenceGraph best = graph;
    std::vector<std::vector<std::string>> bestLines = lines;
    std::vector<std::vector<std::string>> bestFrameLines = frameLines;
    int bestWidth = placed.width;
    for (std::size_t limit = longest; limit > 1 && bestWidth > width; --limit) {
      bool changed = false;
      for (std::size_t i = 0; i < graph.messages.size(); ++i) {
        if (graph.messages[i].labelLength <= limit - 1) continue;
        std::vector<std::string> wrapped = text::wrap(projection.messages()[i]->label, limit - 1);
        std::size_t widest = 0;
        for (const std::string& l : wrapped) widest = std::max(widest, text::characters(l));
        if (wrapped.empty() || widest >= graph.messages[i].labelLength) continue;  // one word longer than the limit
        graph.messages[i].labelLength = widest;
        graph.messages[i].lines = static_cast<int>(wrapped.size());
        lines[i] = std::move(wrapped);
        changed = true;
      }
      for (std::size_t i = 0; i < graph.blocks.size(); ++i) {
        if (graph.blocks[i].labelLength <= limit - 1) continue;
        std::vector<std::string> wrapped = text::wrap(projection.blocks()[i]->label, limit - 1);
        std::size_t widest = 0;
        for (const std::string& l : wrapped) widest = std::max(widest, text::characters(l));
        if (wrapped.empty() || widest >= graph.blocks[i].labelLength) continue;
        graph.blocks[i].labelLength = widest;
        graph.blocks[i].lines = static_cast<int>(wrapped.size());
        frameLines[i] = std::move(wrapped);
        changed = true;
      }
      if (!changed) continue;
      const int now = engine->place(graph).width;
      if (now < bestWidth) {
        best = graph;
        bestLines = lines;
        bestFrameLines = frameLines;
        bestWidth = now;
      }
    }
    graph = std::move(best);
    lines = std::move(bestLines);
    frameLines = std::move(bestFrameLines);
    placed = engine->place(graph);
  }
  s.laneOf = projection.takeLaneOf();
  s.lanes.reserve(projection.lanes().size());
  for (size_t i = 0; i < projection.lanes().size(); ++i)
    s.lanes.push_back({projection.lanes()[i], placed.lanes[i].centre, placed.lanes[i].head});
  s.messages = projection.messages();
  s.labelLines = std::move(lines);
  s.rows.reserve(placed.rows.size());
  for (const layout::RowPlace& r : placed.rows) s.rows.push_back({r.top, r.line, r.bottom});
  for (size_t b = 0; b < placed.blocks.size(); ++b) {
    const IrNode* frame = projection.blocks()[b];
    const layout::BlockPlace& at = placed.blocks[b];
    SequenceFrame f{frame, frame->span.first, frame->span.second, at.top, at.bottom, at.left, at.right, {}, frameLines[b], !frame->over.empty()};
    for (const layout::DividerPlace& d : at.dividers)
      f.dividers.push_back({frame->dividers[d.index].first, d.y, frame->dividers[d.index].second});
    s.frames.push_back(std::move(f));
  }
  s.width = placed.width;
  s.height = placed.height;
  s.margin = placed.headTop;
  s.headHeight = placed.headHeight;
  s.selfWidth = placed.selfWidth;
  figure.sequence = std::move(s);
  return figure;
}

}  // namespace render
}  // namespace core
}  // namespace drift
