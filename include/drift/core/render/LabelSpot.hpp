#ifndef DRIFTCORE_RENDER_LABELSPOT_HPP
#define DRIFTCORE_RENDER_LABELSPOT_HPP

#include <string>
#include <vector>

#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// How a drawing writes a label beside a line, in its own units: pixels for the SVG, cells for the terminal (DS-868).
struct LabelMetrics {
  int charW = 1;               ///< a character's width
  int lineH = 1;               ///< a line's height
  int ascent = 0;              ///< from where a line is written up to its top
  int pad = 0;                 ///< kept clear left and right of the text
  int gap = 0;                 ///< from an upright line to the text beside it, and from a level line's point to the text
  int liftLevel = 0;           ///< from a level line up to where the text above it is written
  int liftUpright = 0;         ///< from a point of an upright line up to where the text beside it is written
  int drop = 0;                ///< from a level line down to where the text under it is written
  bool joinOnLevel = false;    ///< beside a level line the lines are written on one row, joined by ", "
  bool centreOnLevel = false;  ///< beside a level line the text is centred on its point
};

/// Where a label is written, and whether its lines are joined on one row there.
struct LabelPlace {
  Point at;
  bool joined = false;
};

/// The search for where the label of an edge the router left unplaced goes (DS-868), shared by the SVG, its canvas and
/// the terminal, so all three put it in the same place. It tries the drawing's own first spot, then a quarter and three
/// quarters along each segment, the longest first, on one side and then the other; it takes the first spot whose text
/// covers no box and no label placed before and crosses no container's border (DS-897), and the first spot when none
/// is clear.
class LabelSpot {
 public:
  explicit LabelSpot(const LabelMetrics& metrics);
  /// The area the text of `lines` covers, written at `place`.
  Rect boxOf(const LabelPlace& place, const std::vector<std::string>& lines) const;
  /// Where the label goes: `first` when it is clear, else the first clear spot beside `points`. A spot is clear of
  /// `boxes` and `taken` when its text covers none of them, and of `containers` when it is wholly in or wholly out of
  /// each: a label may sit in a module, but not across its border (DS-897).
  LabelPlace find(const LabelPlace& first, const std::vector<Point>& points, const std::vector<std::string>& lines,
                  const std::vector<Rect>& boxes, const std::vector<Rect>& taken,
                  const std::vector<Rect>& containers) const;

 private:
  /// The widest row the text takes: its lines, or all of them on one row.
  int width(const std::vector<std::string>& lines, bool joined) const;
  /// Whether two areas share any part.
  static bool overlaps(const Rect& a, const Rect& b);
  /// Whether `inner` lies wholly in `outer`.
  static bool within(const Rect& inner, const Rect& outer);

  LabelMetrics m_;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_LABELSPOT_HPP
