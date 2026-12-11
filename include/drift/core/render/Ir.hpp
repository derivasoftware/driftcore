#ifndef DRIFTCORE_RENDER_IR_HPP
#define DRIFTCORE_RENDER_IR_HPP

#include <map>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace render {

/// One node of a render-IR document (plantuml-render contract v1): what this engine draws.
struct IrNode {
  std::string id;
  std::string kind;  ///< box, container, note (the class-diagram vocabulary)
  std::string label;
  std::string classifier;
  std::string stereotype;
  std::string parent;
  std::string title;
  std::string href;
  std::string part;                         ///< the part of the drawing it belongs to, in a drawing made of several (DS-245)
  std::optional<bool> abstract;             ///< said of a class or an interface, either way; of anything else not said (DS-418)
  std::map<std::string, std::string> refs;  ///< named references (emitted as data-ref-<key>)
  std::vector<std::vector<std::string>> sections;
  std::vector<std::string> sectionKinds;
  std::pair<int, int> span{-1, -1};                   ///< frame: first and last sequence row
  std::vector<std::pair<int, std::string>> dividers;  ///< frame: else sections
  /// frame: the lifelines a closed frame stands over, by id; such a frame holds no message and stands on a row of its
  /// own, its span that one row (DS-1024). Empty for a frame round the messages it spans.
  std::vector<std::string> over;
  // which sections hold members and the letter a badge carries are the language's: Notation (driftcore L4, L6)
};

/// One relation of a render-IR document.
struct IrEdge {
  std::string from;
  std::string to;
  std::string kind;  ///< inheritance, realization, composition, aggregation, dependency, association, attachment
  std::string label;
  std::string title;
  std::string href;
  std::string part;  ///< the part of the drawing it belongs to, in a drawing made of several (DS-245)
  bool dashed = false;
  int order = -1;                           ///< sequence row of a message
  std::map<std::string, std::string> refs;  ///< named references: expands, span, location

  /// An edge from `from` to `to` of `kind`, saying nothing else yet (DS-418).
  static IrEdge between(const std::string& from, const std::string& to, const std::string& kind);
};

/// One cell of a table: its text, what it is (the renderers draw each kind its own way) and what it says
/// when pointed at.
struct IrCell {
  std::string text;
  std::string kind;
  std::string title;
};

/// One row of a table: its heading and a cell under each column.
struct IrRow {
  std::string label;
  std::string title;
  std::vector<IrCell> cells;
  std::string id;  ///< what the row stands for, when it stands for one thing: its drawing carries it (DS-921); else empty
};

/// A drawing that is a table (DS-251): a corner, the headings of its columns, and its rows.
struct IrTable {
  std::string corner;
  std::vector<std::string> columns;
  std::vector<IrRow> rows;
};

/// A render-IR document, read from JSON; what `ds render` emits and plantuml-render consumes.
struct IrDocument {
  std::string kind;  ///< the diagram's kind, as it is written (class, state, sequence, ...): how it is drawn (DS-443)
  std::string title;
  std::string notice;
  std::optional<IrTable> table;  ///< when written with a column or a row, the document is drawn as this table
  std::vector<IrNode> nodes;
  std::vector<IrEdge> edges;
  /// A drawing made of several, each drawn as itself and laid out beside the last (DS-245): a tour holds the
  /// boxes a behaviour crosses and its sequence. The parts are named in the order they are drawn, and each
  /// node and edge says which one it belongs to.
  std::vector<std::string> parts;

  /// The document a render-IR JSON text holds. A text that is not JSON throws nlohmann::json::parse_error; JSON that is
  /// no render IR throws std::invalid_argument, which says where (REQ-00845-1).
  static IrDocument parse(const std::string& json);

  /// One part of a drawing made of several, as a document of its own: the nodes and edges that belong to it.
  IrDocument part(const std::string& name) const;
  /// Whether it is drawn as its table: one is written, with a column or a row. A table of one column has its rows'
  /// labels and no further column, and is drawn too (DS-778).
  bool drawnAsTable() const;

  /// Relations that differ only in their text, drawn as one: same ends, kind,
  /// dash and link; the labels are joined one per line (as plantuml-render does).
  IrDocument bundled() const;

 private:
  /// What parse reads of a node or an edge (DS-477): its named references, and a text field ("" when it has none).
  static std::map<std::string, std::string> refsOf(const nlohmann::json& j);
  static std::string text(const nlohmann::json& j, const char* key);
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_IR_HPP
