#ifndef DRIFTSPEC_GRAPH_FORMULA_HPP
#define DRIFTSPEC_GRAPH_FORMULA_HPP

#include <string>
#include <utility>
#include <vector>

#include "ds/graph/Graph.hpp"

namespace ds {
namespace graph {

/// The rule language every domain shares (driftcore), as DriftSpec reads it (DS-94, DS-403): what a rule or a
/// definition says, read from its syntax. Kinds and relations are written by name and resolved in the graph's
/// tables, so a base (`classifier`, `depends`) is written as a domain's kind is.

/// One term of a literal: a variable (a bare name), an entity (a qualified name) or a value, as written.
struct Term {
  std::string text;
  bool variable = false;
  bool value = false;
  std::string field = {};     ///< the field read of what the variable is bound to (`r.status`); "" for the entity itself
  std::string property = {};  ///< what the entity bound is, read as a function: name, id or kind; "" for none
};

/// How a literal reads: a relation, a kind, containment, a comparison, a definition applied, the literal argument a
/// call passes, a value matching a pattern, and a flag.
enum class LiteralForm { Relation, Kind, In, Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual, Call, Arg, Matches, Flag };

struct Literal {
  LiteralForm form = LiteralForm::Relation;
  bool negated = false;
  std::string name;  ///< the relation, the kind, the definition or the parameter, as written
  std::vector<Term> terms;
  Location location;
};

/// What a range of `for` binds: every entity of a kind (by descent), optionally inside a box.
struct Range {
  std::string kind;
  std::string variable;
  std::string scope;  ///< as written; "" for the whole graph
  Location location;
};

/// One column of a table: a field of the row, what is related to the row, or a yes/no.
struct Column {
  std::string name;
  std::string form;  ///< "field", "property", "related" or "holds"
  std::string variable;
  std::string field;
  std::string property;
  std::vector<Literal> body;
  Location location;
};

/// A table as the engine answers it: the headings and, per row, a cell under each.
struct Tabulated {
  std::vector<std::string> columns;
  std::vector<std::vector<std::string>> rows;
  std::vector<std::vector<std::string>> kinds;  ///< how each cell reads: "" plain, "against" a no, "none" empty
};

/// What a formula is to the engine: a rule it judges, a definition rules apply, or a table it answers (driftcore: the
/// domain says it, so the engine names no kind of the domain).
enum class Role { Rule, Definition, Table };

/// What a rule or a definition says.
struct Formula {
  Role role = Role::Rule;
  std::vector<Range> ranges;
  std::vector<Literal> where;
  std::vector<std::vector<Literal>> claims;
  bool never = false;
  std::vector<std::string> parameters;
  std::vector<std::vector<Literal>> cases;
  std::vector<Column> columns;
};

/// One binding that breaks a rule: its ranges and where as bound, and for a never the answer that breaks it.
struct Breach {
  std::vector<std::pair<std::string, std::string>> bindings;
  std::vector<std::pair<std::string, std::string>> witness;
  Location location;
};

}  // namespace graph
}  // namespace ds

#endif  // DRIFTSPEC_GRAPH_FORMULA_HPP
