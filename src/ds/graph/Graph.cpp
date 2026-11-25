#include "ds/graph/Graph.hpp"

#include <algorithm>

namespace ds {
namespace graph {

bool Entity::has(const std::string& flag) const { return std::find(flags.begin(), flags.end(), flag) != flags.end(); }

const std::string& Entity::field(const std::string& key) const {
  static const std::string kNone;
  const auto it = fields.find(key);
  return it == fields.end() ? kNone : it->second;
}

const Entity& Graph::declare(const Entity& entity) {
  const auto it = entities_.find(entity.id);
  if (it == entities_.end()) return entities_.emplace(entity.id, entity).first->second;
  if (it->second.expected && !entity.expected) it->second = entity;  // declared at last where it was only named
  return it->second;
}

void Graph::relate(const Relation& relation) {
  from_[relation.from].push_back(relations_.size());
  to_[relation.to].push_back(relations_.size());
  relations_.push_back(relation);
}

const Entity* Graph::find(const std::string& id) const {
  const auto it = entities_.find(id);
  return it == entities_.end() ? nullptr : &it->second;
}

std::vector<const Entity*> Graph::entitiesOf(kind::KindId base) const {
  std::vector<const Entity*> out;
  for (const auto& p : entities_)
    if (!p.second.expected && kinds_->isA(p.second.kind, base)) out.push_back(&p.second);
  return out;
}

std::vector<const Relation*> Graph::relationsOf(kind::KindId base) const {
  std::vector<const Relation*> out;
  for (const auto& r : relations_)
    if (relationKinds_->isA(r.kind, base)) out.push_back(&r);
  return out;
}

std::vector<const Relation*> Graph::from(const std::string& id) const {
  std::vector<const Relation*> out;
  const auto it = from_.find(id);
  if (it != from_.end())
    for (const std::size_t i : it->second) out.push_back(&relations_[i]);
  return out;
}

std::vector<const Relation*> Graph::to(const std::string& id) const {
  std::vector<const Relation*> out;
  const auto it = to_.find(id);
  if (it != to_.end())
    for (const std::size_t i : it->second) out.push_back(&relations_[i]);
  return out;
}

}  // namespace graph
}  // namespace ds
