#ifndef DRIFTCORE_LAYOUT_SECONDJOG_HPP
#define DRIFTCORE_LAYOUT_SECONDJOG_HPP

#include <cstddef>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "drift/core/layout/Band.hpp"
#include "drift/core/layout/JogDraft.hpp"
#include "drift/core/layout/LegSpan.hpp"
#include "drift/core/layout/Point.hpp"
#include "drift/core/layout/Routing.hpp"

namespace drift {
namespace core {
namespace layout {

/// An edge whose one jog passes a box, taken round it by a second (DS-1101): across in the gap under its upper end to
/// a column no box covers down to the gap above its lower end, down that column, and across into its lower end. Of
/// the free columns, the one whose path crosses the fewest other edges, then the shortest run, never one within air
/// of another edge's leg. With every row set, an edge whose second jog adds more than kCap crossings keeps its one
/// jog.
class SecondJog {
 public:
  SecondJog(const Routing& routing, int air);

  /// Whether the draft of an edge from box f to box t passes a box other than a frame; a jog's rows are not set yet,
  /// so a leg to it runs to its band's near side. `its` are the edge's jogs.
  bool passes(int f, int t, const std::vector<Point>& pts, const std::vector<JogDraft>& its) const;

  /// Takes edge `edge`, from anchor a on box f to anchor b on box t, round the boxes by a second jog: its draft, its
  /// jogs and its legs are rewritten. False, and nothing changed, when no gap or free column serves.
  bool reroute(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
               std::multimap<int, LegSpan>& legs) const;
  /// The same, weighing the columns `xs` in increasing order, each asked of blocks one by one: what reroute weighed
  /// before DS-1101's free columns, kept for a test to check reroute picks what it picked.
  bool reroute(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
               std::multimap<int, LegSpan>& legs, const std::vector<int>& xs) const;

  /// Of the rerouted edges, those whose second jog adds more than kCap crossings with the other edges: `single` are
  /// all the routes with the one jog, `twice` with the second, both with their rows set.
  static std::set<std::size_t> costly(const std::set<std::size_t>& rerouted, const std::map<std::size_t, std::vector<Point>>& single,
                                      const std::map<std::size_t, std::vector<Point>>& twice);

 private:
  /// The most crossings a second jog may add. On driftspec's 175 drawings with boxes (sequences aside), from
  /// DS-1086's 482 crossings and 138 edges through boxes, crossings / through boxes by cap:
  ///   0: 454 / 83     1: 474 / 60     2: 496 / 44     3: 514 / 33     none: 605 / 6
  /// 2 clears two thirds of them for +2.9% crossings; 3 buys 11 more for 18 crossings. No drawing gets taller at any.
  static constexpr int kCap = 2;

  /// reroute's work: of the columns `xs`, or with none given of columnsIn over freeRuns.
  bool weigh(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
             std::multimap<int, LegSpan>& legs, const std::vector<int>* xs) const;
  /// The runs of columns no box shuts for an edge from top down to bottom, round by the gaps upper and lower, in
  /// increasing order: per column, blocks says the same (DS-1101).
  std::vector<std::pair<int, int>> freeRuns(int f, int t, Point top, Point bottom, const Band& upper, const Band& lower) const;
  /// The columns reroute weighs, in increasing order: the ends of every free run and, inside them, either side of each
  /// of `turns`, the columns where a term of the weighing (another edge's leg or jog, or the run's bend) turns. They
  /// hold the column a scan of every column picks (DS-1101).
  static std::vector<int> columnsIn(const std::vector<std::pair<int, int>>& pieces, const std::vector<int>& turns);
  /// Whether a box other than f, t and the frames overlaps x0..x1 over y0..y1, with `pad` of air round it.
  bool blocks(int f, int t, int x0, int x1, int y0, int y1, int pad) const;
  /// The same, asking every box: what blocks did before DS-1101 indexed the boxes by x, for reroute given columns.
  bool blocksEvery(int f, int t, int x0, int x1, int y0, int y1, int pad) const;
  /// How many legs of edges other than `edge` run within air of x over (y0, y1).
  int beside(const std::multimap<int, LegSpan>& legs, std::size_t edge, int x, int y0, int y1) const;

  const Routing& routing_;
  int air_;
  std::vector<bool> leaf_;  ///< by box: whether no other box lies inside it
  int minX_ = 0;
  int maxX_ = 0;
  std::vector<int> byX_;  ///< the boxes blocks looks at (no frame, some width), by x
  int widest_ = 0;        ///< the widest of them
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SECONDJOG_HPP
