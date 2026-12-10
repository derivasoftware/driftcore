#include "drift/core/facts/FactBase.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace facts {

std::uint32_t FactBase::rowOf(const drift::core::memory::Column<std::uint32_t>& byName, std::uint32_t name) noexcept {
  return name == none() || name >= byName.size() ? none() : byName[name];
}

void FactBase::setRow(drift::core::memory::Column<std::uint32_t>& out_byName, std::uint32_t name, std::uint32_t row) {
  if (out_byName.size() <= name) out_byName.append(name + 1 - out_byName.size(), none());
  out_byName[name] = row;
}

std::invalid_argument FactBase::refused(const char* what, std::string_view name) {
  return std::invalid_argument(std::string(what) + " '" + std::string(name) + "'");
}

std::uint32_t FactBase::fieldOfKind(std::uint32_t kindRow, std::uint32_t name) const noexcept {
  for (std::uint32_t f = kindFirstField_[kindRow]; f != none(); f = fieldNext_[f]) {
    if (fieldName_[f] == name) return f;
  }
  return none();
}

void FactBase::writable(const char* where) const noexcept {
  memory::Misuse::expect(!sealed_, where, "a write after seal");
}

std::string_view FactBase::text(std::uint32_t id) const noexcept {
  return id == none() ? std::string_view() : names_.view(id);
}

std::uint32_t FactBase::kind(std::string_view name, Perspective perspective, Containment children) {
  writable("FactBase::kind");
  const std::uint32_t row = kindNamed(name);
  if (row != none()) {
    if (perspectiveOf(row) != perspective || childrenOf(row) != children) throw refused("a kind declared two ways:", name);
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  kindPerspective_.push(static_cast<std::uint8_t>(perspective));
  kindChildren_.push(static_cast<std::uint8_t>(children));
  kindFirstField_.push(none());
  const std::uint32_t made = kindName_.push(id);
  setRow(kindOfName_, id, made);
  return made;
}

std::uint32_t FactBase::relationKind(std::string_view name, bool derived) {
  writable("FactBase::relationKind");
  const std::uint32_t row = relationKindNamed(name);
  if (row != none()) {
    if (this->derived(row) != derived) throw refused("a relation kind declared two ways:", name);
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  relationDerived_.push(derived ? 1 : 0);
  const std::uint32_t made = relationName_.push(id);
  setRow(relationKindOfName_, id, made);
  return made;
}

std::uint32_t FactBase::field(std::string_view kind, std::string_view name, FieldClass fieldClass) {
  writable("FactBase::field");
  const std::uint32_t kindRow = kindNamed(kind);
  if (kindRow == none()) throw refused("a field of an undeclared kind:", kind);
  const std::uint32_t row = fieldNamed(kind, name);
  if (row != none()) {
    if (classOf(row) != fieldClass) throw refused("a field declared two ways:", std::string(kind) + " " + std::string(name));
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  fieldClass_.push(static_cast<std::uint8_t>(fieldClass));
  fieldKind_.push(kindRow);
  fieldNext_.push(kindFirstField_[kindRow]);  // the kind's list, newest first
  const std::uint32_t made = fieldName_.push(id);
  kindFirstField_[kindRow] = made;
  return made;
}

std::uint32_t FactBase::fieldNamed(std::string_view kind, std::string_view name) const noexcept {
  const std::uint32_t kindRow = kindNamed(kind);
  const std::uint32_t id = names_.find(name);
  if (kindRow == none() || id == none()) return none();
  return fieldOfKind(kindRow, id);
}

std::uint32_t FactBase::entity(std::string_view key, std::string_view kind, std::string_view parent) {
  writable("FactBase::entity");
  const std::uint32_t kindRow = kindNamed(kind);
  if (kindRow == none()) throw refused("an undeclared kind:", kind);
  return entity(key, kindRow, parent);
}

std::uint32_t FactBase::entity(std::string_view key, std::uint32_t kind, std::string_view parent) {
  writable("FactBase::entity");
  if (kind >= kinds()) throw refused("an undeclared kind, row", std::to_string(kind));
  const std::uint32_t known = names_.size();
  const std::uint32_t id = names_.intern(key);  // one hash: a key new to the names is no entity's yet
  if (id < known && rowOf(entityOfName_, id) != none()) throw refused("a key used twice:", key);
  const std::uint32_t parentId = parent.empty() ? none() : names_.intern(parent);
  const std::uint32_t row = entityKey_.push(id);
  setRow(entityOfName_, id, row);
  entityLastValue_.push(none());
  entityKind_.push(kind);
  entityParentKey_.push(parentId);
  entityParent_.push(none());  // found by seal, once every entity is written
  return row;
}

void FactBase::value(std::string_view key, std::string_view field, std::string_view text) {
  writable("FactBase::value");
  const std::uint32_t entityRow = entityOf(key);
  if (entityRow == none()) throw refused("a value on no entity:", key);
  const std::uint32_t fieldId = names_.find(field);
  const std::uint32_t fieldRow = fieldId == none() ? none() : fieldOfKind(entityKind_[entityRow], fieldId);
  if (fieldRow == none()) throw refused("a field its kind does not declare:", field);
  value(entityRow, fieldRow, text);
}

std::uint32_t FactBase::fieldOf(std::uint32_t kind, std::string_view name) const noexcept {
  const std::uint32_t id = names_.find(name);
  if (kind >= kindName_.size() || id == none()) return none();
  return fieldOfKind(kind, id);
}

void FactBase::value(std::uint32_t entityRow, std::uint32_t fieldRow, std::string_view text) {
  writable("FactBase::value");
  if (entityRow >= entityKey_.size()) throw refused("a value on no entity, row", std::to_string(entityRow));
  if (fieldRow >= fieldName_.size() || fieldKind_[fieldRow] != entityKind_[entityRow])
    throw refused("a field its kind does not declare, row", std::to_string(fieldRow));
  for (std::uint32_t v = entityLastValue_[entityRow]; v != none(); v = valueBefore_[v]) {  // the entity's few, newest first
    if (valueField_[v] == fieldRow)
      throw refused("a field written twice:", std::string(key(entityRow)) + " " + std::string(fieldName(fieldRow)));
  }
  const std::uint32_t id = names_.intern(text);
  valueBefore_.push(entityLastValue_[entityRow]);
  entityLastValue_[entityRow] = valueEntity_.size();
  valueEntity_.push(entityRow);
  valueField_.push(fieldRow);
  valueText_.push(id);
}

std::uint32_t FactBase::relation(std::string_view kind, std::string_view from, std::string_view to,
                                 std::string_view qualifier) {
  writable("FactBase::relation");
  const std::uint32_t kindRow = relationKindNamed(kind);
  if (kindRow == none()) throw refused("an undeclared relation kind:", kind);
  return relation(kindRow, from, to, qualifier);
}

std::uint32_t FactBase::relation(std::uint32_t kind, std::string_view from, std::string_view to,
                                 std::string_view qualifier) {
  writable("FactBase::relation");
  if (kind >= relationKinds()) throw refused("an undeclared relation kind, row", std::to_string(kind));
  const std::uint32_t f = names_.intern(from);
  const std::uint32_t t = names_.intern(to);
  const std::uint32_t q = qualifier.empty() ? none() : names_.intern(qualifier);
  relationFrom_.push(f);
  relationTo_.push(t);
  relationQualifier_.push(q);
  return relationKind_.push(kind);
}

std::uint32_t FactBase::finding(std::string_view code, std::string_view severity, std::string_view subject,
                                const std::vector<std::string_view>& bound, std::string_view message,
                                std::string_view place) {
  writable("FactBase::finding");
  for (const std::string_view k : bound) bound_.push(names_.intern(k));
  findingBoundEnd_.push(bound_.size());  // one past its last bound key
  const std::uint32_t c = names_.intern(code);
  const std::uint32_t s = names_.intern(severity);
  const std::uint32_t subj = subject.empty() ? none() : names_.intern(subject);
  const std::uint32_t m = names_.intern(message);
  const std::uint32_t p = names_.intern(place);
  findingSeverity_.push(s);
  findingSubject_.push(subj);
  findingMessage_.push(m);
  findingPlace_.push(p);
  return findingCode_.push(c);
}

void FactBase::frame(Frame frame) {
  writable("FactBase::frame");
  frame_ = std::move(frame);
}

void FactBase::seal() {
  writable("FactBase::seal");
  const std::uint32_t n = entities();
  drift::core::memory::Column<std::uint32_t> from(n);
  drift::core::memory::Column<std::uint32_t> to(n);
  for (std::uint32_t e = 0; e < n; ++e) {
    const std::uint32_t parentId = entityParentKey_[e];
    if (parentId == none()) continue;
    const std::uint32_t parent = parentId < entityOfName_.size() ? entityOfName_[parentId] : none();
    entityParent_[e] = parent;
    if (parent == none()) continue;
    from.push(parent);
    to.push(e);
  }
  children_.build(n, from, to);
  from.reset();
  to.reset();
  for (std::uint32_t v = 0; v < valueEntity_.size(); ++v) {
    from.push(valueEntity_[v]);
    to.push(v);
  }
  valuesOf_.build(n, from, to);
  // the relations by kind, a counting sort, so each name's rows come grouped by kind in both indexes
  drift::core::memory::Column<std::uint32_t> start(relationKinds() + 1);
  start.append(relationKinds() + 1, 0);
  for (std::uint32_t r = 0; r < relations(); ++r) ++start[relationKind_[r] + 1];
  for (std::uint32_t k = 0; k < relationKinds(); ++k) start[k + 1] += start[k];
  drift::core::memory::Column<std::uint32_t> order(relations());
  order.append(relations(), none());
  for (std::uint32_t r = 0; r < relations(); ++r) order[start[relationKind_[r]]++] = r;
  const std::uint32_t nodes = names_.size();
  from.reset();
  to.reset();
  for (std::uint32_t i = 0; i < relations(); ++i) {
    from.push(relationFrom_[order[i]]);
    to.push(order[i]);
  }
  forward_.build(nodes, from, to);
  from.reset();
  for (std::uint32_t i = 0; i < relations(); ++i) from.push(relationTo_[order[i]]);
  backward_.build(nodes, from, to);
  sealed_ = true;
}

std::string_view FactBase::kindName(std::uint32_t kind) const { return names_.view(kindName_[kind]); }

Perspective FactBase::perspectiveOf(std::uint32_t kind) const {
  return static_cast<Perspective>(kindPerspective_[kind]);
}

Containment FactBase::childrenOf(std::uint32_t kind) const { return static_cast<Containment>(kindChildren_[kind]); }

std::string_view FactBase::relationKindName(std::uint32_t relationKind) const {
  return names_.view(relationName_[relationKind]);
}

bool FactBase::derived(std::uint32_t relationKind) const { return relationDerived_[relationKind] != 0; }

std::string_view FactBase::fieldName(std::uint32_t field) const { return names_.view(fieldName_[field]); }

std::uint32_t FactBase::fieldKindOf(std::uint32_t field) const { return fieldKind_[field]; }

FieldClass FactBase::classOf(std::uint32_t field) const { return static_cast<FieldClass>(fieldClass_[field]); }

std::uint32_t FactBase::entityOf(std::string_view key) const noexcept {
  const std::uint32_t id = names_.find(key);
  return id == none() || id >= entityOfName_.size() ? none() : entityOfName_[id];
}

std::string_view FactBase::key(std::uint32_t entity) const { return names_.view(entityKey_[entity]); }

std::uint32_t FactBase::kindOf(std::uint32_t entity) const { return entityKind_[entity]; }

std::string_view FactBase::parentKey(std::uint32_t entity) const { return text(entityParentKey_[entity]); }

std::uint32_t FactBase::parentOf(std::uint32_t entity) const {
  memory::Misuse::expect(sealed_, "FactBase::parentOf", "a read before seal");
  return entityParent_[entity];
}

drift::core::memory::CsrRange FactBase::children(std::uint32_t entity) const {
  memory::Misuse::expect(sealed_, "FactBase::children", "a read before seal");
  return children_.targets(entity);
}

std::vector<std::pair<std::uint32_t, std::string_view>> FactBase::values(std::uint32_t entity) const {
  memory::Misuse::expect(sealed_, "FactBase::values", "a read before seal");
  std::vector<std::pair<std::uint32_t, std::string_view>> out;
  for (const std::uint32_t v : valuesOf_.targets(entity)) out.emplace_back(valueField_[v], names_.view(valueText_[v]));
  return out;
}

std::optional<std::string_view> FactBase::valueOf(std::uint32_t entity, std::string_view field) const {
  const std::uint32_t fieldRow = fieldNamed(kindName(entityKind_[entity]), field);
  if (fieldRow == none()) return std::nullopt;
  for (const auto& [f, t] : values(entity)) {
    if (f == fieldRow) return t;
  }
  return std::nullopt;
}

std::uint32_t FactBase::relationKindOf(std::uint32_t relation) const { return relationKind_[relation]; }

std::string_view FactBase::from(std::uint32_t relation) const { return names_.view(relationFrom_[relation]); }

std::string_view FactBase::to(std::uint32_t relation) const { return names_.view(relationTo_[relation]); }

std::string_view FactBase::qualifier(std::uint32_t relation) const { return text(relationQualifier_[relation]); }

drift::core::memory::CsrRange FactBase::range(const drift::core::memory::Csr& index, std::uint32_t relationKind,
                                               std::uint32_t name) const {
  if (relationKind >= relationKinds() || name == none() || name >= index.nodes()) return {};
  const drift::core::memory::CsrRange all = index.targets(name);
  const auto byKind = [this](std::uint32_t row) { return relationKind_[row]; };
  const auto* first = std::partition_point(all.begin(), all.end(), [&](std::uint32_t r) { return byKind(r) < relationKind; });
  const auto* last = std::partition_point(first, all.end(), [&](std::uint32_t r) { return byKind(r) == relationKind; });
  return drift::core::memory::CsrRange{first, last};
}

drift::core::memory::CsrRange FactBase::outgoing(std::uint32_t relationKind, std::string_view key) const {
  memory::Misuse::expect(sealed_, "FactBase::outgoing", "a read before seal");
  return range(forward_, relationKind, names_.find(key));
}

drift::core::memory::CsrRange FactBase::incoming(std::uint32_t relationKind, std::string_view key) const {
  memory::Misuse::expect(sealed_, "FactBase::incoming", "a read before seal");
  return range(backward_, relationKind, names_.find(key));
}

std::string_view FactBase::code(std::uint32_t finding) const { return names_.view(findingCode_[finding]); }

std::string_view FactBase::severity(std::uint32_t finding) const { return names_.view(findingSeverity_[finding]); }

std::string_view FactBase::subject(std::uint32_t finding) const { return text(findingSubject_[finding]); }

std::vector<std::string_view> FactBase::boundKeys(std::uint32_t finding) const {
  const std::uint32_t first = finding == 0 ? 0 : findingBoundEnd_[finding - 1];
  std::vector<std::string_view> out;
  for (std::uint32_t b = first; b < findingBoundEnd_[finding]; ++b) out.push_back(names_.view(bound_[b]));
  return out;
}

std::vector<std::pair<std::uint32_t, std::uint32_t>> FactBase::valueIds(std::uint32_t entity) const {
  memory::Misuse::expect(sealed_, "FactBase::valueIds", "a read before seal");
  std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
  for (const std::uint32_t v : valuesOf_.targets(entity)) out.emplace_back(valueField_[v], valueText_[v]);
  return out;
}

std::vector<std::uint32_t> FactBase::boundIds(std::uint32_t finding) const {
  const std::uint32_t first = finding == 0 ? 0 : findingBoundEnd_[finding - 1];
  std::vector<std::uint32_t> out;
  for (std::uint32_t b = first; b < findingBoundEnd_[finding]; ++b) out.push_back(bound_[b]);
  return out;
}

std::string_view FactBase::message(std::uint32_t finding) const { return names_.view(findingMessage_[finding]); }

std::string_view FactBase::place(std::uint32_t finding) const { return names_.view(findingPlace_[finding]); }

}  // namespace facts
}  // namespace core
}  // namespace drift
