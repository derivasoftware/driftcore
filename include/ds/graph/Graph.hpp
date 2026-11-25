#ifndef DRIFTSPEC_GRAPH_GRAPH_HPP
#define DRIFTSPEC_GRAPH_GRAPH_HPP

#include <map>
#include <string>
#include <vector>

#include "ds/kind/KindTable.hpp"

namespace ds {
namespace graph {

/// Where something is written: a file, and lines and columns from 1, its end included when known.
struct Location {
  std::string file;
  int line = 0;
  int column = 0;
  int endLine = 0;
};

/// An entity of any domain (driftcore): what every kind has. Its kind is an id of the graph's entity table, so a
/// mechanism that asks for a base finds it whatever domain declared it.
struct Entity {
  kind::KindId kind = 0;
  std::string id;     ///< its identity: a qualified name, or an artefact's id
  std::string name;   ///< the simple name as written
  std::string scope;  ///< the identity of what holds it; "" at the top
  std::map<std::string, std::string> fields;
  std::vector<std::string> flags;
  Location location;
  bool expected = false;  ///< named somewhere and declared nowhere

  bool has(const std::string& flag) const;
  /// The value of a field; "" when it carries none.
  const std::string& field(const std::string& key) const;
};

/// A relation between two identities, of a kind of the graph's relation table.
struct Relation {
  kind::KindId kind = 0;
  std::string from;
  std::string to;
  Location location;
};

/// The entities and relations of a workspace, in the kinds of the two tables it is given, which outlive it (driftcore).
/// It answers by descent: what is asked of a base is answered for every kind below it.
class Graph {
 public:
  Graph(const kind::KindTable& kinds, const kind::KindTable& relationKinds) : kinds_(&kinds), relationKinds_(&relationKinds) {}

  /// An entity enters, or meets the one kept under its identity: the one kept comes back.
  const Entity& declare(const Entity& entity);
  void relate(const Relation& relation);

  const Entity* find(const std::string& id) const;
  const std::map<std::string, Entity>& entities() const { return entities_; }
  const std::vector<Relation>& relations() const { return relations_; }
  /// Every declared entity whose kind is-a `base`, in identity order.
  std::vector<const Entity*> entitiesOf(kind::KindId base) const;
  /// Every relation whose kind is-a `base`, in the order related.
  std::vector<const Relation*> relationsOf(kind::KindId base) const;
  /// The relations leaving an identity, and reaching it, in the order related.
  std::vector<const Relation*> from(const std::string& id) const;
  std::vector<const Relation*> to(const std::string& id) const;

  const kind::KindTable& kinds() const { return *kinds_; }
  const kind::KindTable& relationKinds() const { return *relationKinds_; }

 private:
  const kind::KindTable* kinds_;
  const kind::KindTable* relationKinds_;
  std::map<std::string, Entity> entities_;
  std::vector<Relation> relations_;
  std::map<std::string, std::vector<std::size_t>> from_;
  std::map<std::string, std::vector<std::size_t>> to_;
};

}  // namespace graph
}  // namespace ds

#endif  // DRIFTSPEC_GRAPH_GRAPH_HPP
