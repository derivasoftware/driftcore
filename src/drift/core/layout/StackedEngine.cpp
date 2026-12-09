#include "drift/core/layout/StackedEngine.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <map>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace layout {

SequencePlacement StackedEngine::place(const SequenceGraph& graph) const {
  const SequenceSpacing& S = spacing_;
  const std::vector<SequenceMessage>& messages = graph.messages;
  SequencePlacement out;
  const size_t count = graph.lanes.size();
  if (count == 0) return out;
  std::vector<int> head(count), centre(count, 0);
  for (size_t i = 0; i < count; ++i)
    head[i] = static_cast<int>(graph.lanes[i].labelLength) * S.advance + (graph.lanes[i].actor ? S.actorPad : S.headPad);

  // ---- lanes: gaps wide enough for the heads and for the labels crossing them
  std::vector<int> gap(count, 0);
  auto half = [&](size_t i) { return (head[i] + 1) / 2; };
  for (size_t i = 0; i + 1 < count; ++i) gap[i] = half(i) + half(i + 1) + S.laneGap;
  auto need = [&](size_t a, size_t b, int width) {
    if (a >= b || b >= count) return;
    int have = 0;
    for (size_t j = a; j < b; ++j) have += gap[j];
    if (have >= width) return;
    const int deficit = width - have, each = deficit / static_cast<int>(b - a);
    for (size_t j = a; j < b; ++j) gap[j] += each;
    gap[b - 1] += deficit - each * static_cast<int>(b - a);
  };
  for (const SequenceMessage& m : messages) {
    const size_t a = m.from, b = m.to;
    const int textW = static_cast<int>(m.labelLength) * S.advance;
    if (a == b) {
      if (a + 1 < count) need(a, a + 1, S.selfWidth + S.selfLead + textW + S.selfTail + half(a + 1));
    } else {
      need(std::min(a, b), std::max(a, b), textW + S.crossPad);
    }
  }
  int x = S.marginX + half(0) + S.edge;
  for (size_t i = 0; i < count; ++i) {
    centre[i] = x;
    if (i + 1 < count) x += gap[i];
  }
  int width = centre.back() + half(count - 1) + S.edge + S.marginX;
  for (const SequenceMessage& m : messages)  // the last lane has no gap to make room for what it says to itself
    if (m.from == m.to && m.to + 1 == count)
      width = std::max(width, centre[m.to] + S.selfWidth + S.selfLead + static_cast<int>(m.labelLength) * S.advance + S.selfTail);

  // ---- frames and rows
  struct Frame {
    const SequenceBlock* block;
    int first, last;
    int depth = 0;  // frames enclosing it
    int inner = 0;  // levels nested inside it
    int top = 0, bottom = 0, left = 0, right = 0;
  };
  std::vector<Frame> frames;
  for (const SequenceBlock& b : graph.blocks) frames.push_back({&b, b.first, b.last});
  for (size_t i = 0; i < frames.size(); ++i) {
    for (size_t j = 0; j < frames.size(); ++j) {
      if (i == j) continue;
      // a frame with the same rows as one listed before it is inside that one: a branch that is all one nested
      // alt spans what its alt spans, and frames are listed outer first (DS-692)
      const bool same = frames[j].first == frames[i].first && frames[i].last == frames[j].last;
      const bool inside = frames[j].first <= frames[i].first && frames[i].last <= frames[j].last &&
                          (frames[j].first < frames[i].first || frames[i].last < frames[j].last || (same && j < i));
      if (inside) ++frames[i].depth;
    }
  }
  for (size_t i = 0; i < frames.size(); ++i) {
    for (size_t j = 0; j < frames.size(); ++j) {
      if (i != j && frames[i].first <= frames[j].first && frames[j].last <= frames[i].last && frames[j].depth > frames[i].depth) {
        frames[i].inner = std::max(frames[i].inner, frames[j].depth - frames[i].depth);
      }
    }
  }
  // the rows that draw something, in order: a message's, or a closed frame's, which stands on a row of its own and
  // holds no message (DS-1024); with no closed frame they are the messages' rows, as they always were
  std::vector<std::pair<int, const SequenceMessage*>> drawn;
  for (const SequenceMessage& m : messages) drawn.push_back({m.row, &m});
  for (const SequenceBlock& b : graph.blocks)
    if (!b.over.empty()) drawn.push_back({b.first, nullptr});
  std::stable_sort(drawn.begin(), drawn.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  const int rowsCount = drawn.empty() ? 0 : drawn.back().first + 1;
  std::vector<int> rowStart(rowsCount, 0), rowLine(rowsCount, 0), rowEnd(rowsCount, 0);
  std::vector<std::vector<Frame*>> opensAt(rowsCount), closesAt(rowsCount);
  // the dividers at each row: the frame each divides and which of its dividers it is (DS-692)
  std::vector<std::vector<std::pair<Frame*, size_t>>> dividersAt(rowsCount);
  std::map<std::pair<const Frame*, size_t>, int> dividerY;
  for (Frame& f : frames) {
    if (f.first < rowsCount) opensAt[f.first].push_back(&f);
    if (f.last < rowsCount) closesAt[f.last].push_back(&f);
    for (size_t k = 0; k < f.block->dividers.size(); ++k) {
      const int d = f.block->dividers[k];
      if (d < rowsCount) dividersAt[d].push_back({&f, k});
    }
  }
  for (auto& v : dividersAt) std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first->depth < b.first->depth; });
  for (auto& v : opensAt) std::sort(v.begin(), v.end(), [](Frame* a, Frame* b) { return a->depth < b->depth; });   // outer first
  for (auto& v : closesAt) std::sort(v.begin(), v.end(), [](Frame* a, Frame* b) { return a->depth > b->depth; });  // inner first
  int y = S.marginY + S.headHeight + S.headGap;
  for (const auto& row : drawn) {
    const int r = row.first;
    const SequenceMessage* m = row.second;
    rowStart[r] = y;
    // a divider at a row goes before the header of any frame opening there that is deeper than the frame it divides:
    // an else whose branch starts with a nested alt is drawn in its own frame, above that alt (DS-692)
    size_t placedDividers = 0;
    const auto divideTo = [&](int depth) {
      for (; placedDividers < dividersAt[r].size() && dividersAt[r][placedDividers].first->depth < depth; ++placedDividers) {
        dividerY[{dividersAt[r][placedDividers].first, dividersAt[r][placedDividers].second}] = y + S.dividerOffset;
        y += S.dividerLead;
      }
    };
    for (size_t k = 0; k < opensAt[r].size(); ++k) {
      divideTo(opensAt[r][k]->depth);
      opensAt[r][k]->top = y + S.frameGap;
      // a condition on more lines than one takes their room under the frame's top (DS-904)
      y += S.frameLead + (std::max(1, opensAt[r][k]->block->lines) - 1) * S.labelLine;
    }
    divideTo(std::numeric_limits<int>::max());
    // a label on more lines than one takes their room: above its arrow, or below the loop of a message to its own lane
    if (m == nullptr) {  // a closed frame's body, under its header: a row's height, its label written in it
      rowLine[r] = y + S.lineOffset;
      y += S.rowHeight;
    } else {
      const int more = (std::max(1, m->lines) - 1) * S.labelLine;
      rowLine[r] = y + S.lineOffset + (m->from == m->to ? 0 : more);
      y += (m->from == m->to ? S.selfHeight : S.rowHeight) + more;
    }
    for (size_t k = 0; k < closesAt[r].size(); ++k) {
      closesAt[r][k]->bottom = y + S.frameBottom;
      y += S.frameGap;
    }
    rowEnd[r] = y;
  }
  const int bottomY = y + S.bottomPad;
  for (Frame& f : frames) {
    int left = width, right = 0;
    for (const SequenceMessage& m : messages) {
      if (m.row < f.first || m.row > f.last) continue;
      left = std::min({left, centre[m.from], centre[m.to]});
      right = std::max({right, centre[m.from], centre[m.to]});
      if (m.from == m.to)
        right = std::max(right, centre[m.to] + S.selfWidth + static_cast<int>(m.labelLength) * S.advance + S.selfFrameTail);
    }
    for (const SequenceBlock& b : graph.blocks) {  // a closed frame in its rows, itself too, spans the lanes it stands over
      if (b.first < f.first || f.last < b.last) continue;
      for (const std::size_t lane : b.over) {
        left = std::min(left, centre[lane]);
        right = std::max(right, centre[lane]);
      }
    }
    f.left = left - S.frameSide - S.frameInset * f.inner;
    f.right = right + S.frameSide + S.frameInset * f.inner;
    const int labelW = S.frameLabelLead + static_cast<int>(f.block->classifierLength) * S.smallAdvance + S.frameLabelGap +
                       static_cast<int>(f.block->labelLength) * S.smallAdvance + S.frameLabelTail;
    if (f.block->over.empty()) {
      f.right = std::max(f.right, f.left + labelW);
    } else {  // a closed frame's label is in its body, under its tab: it widens on both sides, centred on its lanes (DS-1024)
      const int need = 2 * S.frameLabelLead + S.frameLabelTail +
                       static_cast<int>(std::max(f.block->classifierLength, f.block->labelLength)) * S.smallAdvance;
      const int grow = std::max(0, need - (f.right - f.left));
      f.left = std::max(S.marginX, f.left - grow / 2);
      f.right = std::max(f.right, f.left + need);
    }
    // a divider's label is written inside the frame, in brackets: an else if's condition may be the longest of them
    const int dividerW = f.block->dividerLength == 0 ? 0 : S.frameLabelLead + static_cast<int>(f.block->dividerLength + 2) * S.smallAdvance + S.frameLabelTail;
    f.right = std::max(f.right, f.left + dividerW);
    width = std::max(width, f.right + S.marginX);
  }
  // a frame holds the frames inside it (DS-887): one widened for its own label widens each frame round it, innermost
  // first, so a frame never sticks out past the frame that holds it
  std::vector<Frame*> deepestFirst;
  for (Frame& f : frames) deepestFirst.push_back(&f);
  std::stable_sort(deepestFirst.begin(), deepestFirst.end(), [](const Frame* a, const Frame* b) { return a->depth > b->depth; });
  for (Frame* outer : deepestFirst) {
    for (const Frame& inner : frames) {
      if (&inner == outer || inner.depth <= outer->depth || inner.first < outer->first || outer->last < inner.last) continue;
      outer->left = std::min(outer->left, inner.left - S.frameInset);
      outer->right = std::max(outer->right, inner.right + S.frameInset);
    }
    width = std::max(width, outer->right + S.marginX);
  }

  // what was placed
  out.lanes.reserve(count);
  for (size_t i = 0; i < count; ++i) out.lanes.push_back({centre[i], head[i]});
  out.rows.reserve(rowsCount);
  for (int r = 0; r < rowsCount; ++r) out.rows.push_back({rowStart[r], rowLine[r], rowEnd[r]});
  out.blocks.reserve(frames.size());
  for (const Frame& f : frames) {
    BlockPlace placed{f.top, f.bottom, f.left, f.right, {}};
    for (size_t k = 0; k < f.block->dividers.size(); ++k) {
      if (f.block->dividers[k] >= rowsCount) continue;
      placed.dividers.push_back({k, dividerY.at({&f, k})});  // where the row's lead placed it, among the headers
    }
    out.blocks.push_back(std::move(placed));
  }
  out.width = width;
  out.height = bottomY;
  out.headTop = S.marginY;
  out.headHeight = S.headHeight;
  out.selfWidth = S.selfWidth;
  return out;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
