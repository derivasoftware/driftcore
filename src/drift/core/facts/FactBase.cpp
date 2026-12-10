#include "drift/core/facts/FactBase.hpp"

#include <stdexcept>
#include <string>

#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace facts {

std::uint64_t FactBase::wordKey(std::uint32_t space, std::uint32_t name) noexcept {
  return (static_cast<std::uint64_t>(space) << 32) | name;
}

std::invalid_argument FactBase::refused(const char* what, std::string_view name) {
  return std::invalid_argument(std::string(what) + " '" + std::string(name) + "'");
}

std::uint32_t FactBase::word(std::uint8_t space, std::string_view name) const noexcept {
  const std::uint32_t id = names_.find(name);
  if (id == none()) return none();
  const auto it = wordRow_.find(wordKey(space, id));
  return it == wordRow_.end() ? none() : it->second;
}

void FactBase::declare(std::uint8_t space, std::string_view name, std::uint32_t row) {
  wordRow_.emplace(wordKey(space, names_.intern(name)), row);
}

void FactBase::writable(const char* where) const noexcept {
  memory::Misuse::expect(!sealed_, where, "a write after seal");
}

std::string_view FactBase::text(std::uint32_t id) const noexcept {
  return id == none() ? std::string_view() : names_.view(id);
}

std::uint32_t FactBase::kind(std::string_view name, Perspective perspective, Containment children) {
  writable("FactBase::kind");
  const std::uint32_t row = word(kKind, name);
  if (row != none()) {
    if (perspectiveOf(row) != perspective || childrenOf(row) != children) throw refused("a kind declared two ways:", name);
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  kindPerspective_.push(static_cast<std::uint8_t>(perspective));
  kindChildren_.push(static_cast<std::uint8_t>(children));
  const std::uint32_t made = kindName_.push(id);
  declare(kKind, name, made);
  return made;
}

std::uint32_t FactBase::relationKind(std::string_view name, bool derived) {
  writable("FactBase::relationKind");
  const std::uint32_t row = word(kRelation, name);
  if (row != none()) {
    if (this->derived(row) != derived) throw refused("a relation kind declared two ways:", name);
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  relationDerived_.push(derived ? 1 : 0);
  const std::uint32_t made = relationName_.push(id);
  declare(kRelation, name, made);
  return made;
}

std::uint32_t FactBase::field(std::string_view kind, std::string_view name, FieldClass fieldClass) {
  writable("FactBase::field");
  const std::uint32_t kindRow = word(kKind, kind);
  if (kindRow == none()) throw refused("a field of an undeclared kind:", kind);
  const std::uint32_t row = fieldNamed(kind, name);
  if (row != none()) {
    if (classOf(row) != fieldClass) throw refused("a field declared two ways:", std::string(kind) + " " + std::string(name));
    return row;
  }
  const std::uint32_t id = names_.intern(name);
  fieldClass_.push(static_cast<std::uint8_t>(fieldClass));
  fieldKind_.push(kindRow);
  const std::uint32_t made = fieldName_.push(id);
  fieldRow_.emplace(wordKey(kindRow, id), made);
  return made;
}

std::uint32_t FactBase::fieldNamed(std::string_view kind, std::string_view name) const noexcept {
  const std::uint32_t kindRow = word(kKind, kind);
  const std::uint32_t id = names_.find(name);
  if (kindRow == none() || id == none()) return none();
  const auto it = fieldRow_.find(wordKey(kindRow, id));
  return it == fieldRow_.end() ? none() : it->second;
}

std::uint32_t FactBase::entity(std::string_view key, std::string_view kind, std::string_view parent) {
  writable("FactBase::entity");
  const std::uint32_t kindRow = word(kKind, kind);
  if (kindRow == none()) throw refused("an undeclared kind:", kind);
  if (entityOf(key) != none()) throw refused("a key used twice:", key);
  const std::uint32_t id = names_.intern(key);
  const std::uint32_t parentId = parent.empty() ? none() : names_.intern(parent);
  if (entityOfName_.size() <= id) entityOfName_.append(id + 1 - entityOfName_.size(), none());
  const std::uint32_t row = entityKey_.push(id);
  entityOfName_[id] = row;
  entityKind_.push(kindRow);
  entityParentKey_.push(parentId);
  entityParent_.push(none());  // found by seal, once every entity is written
  return row;
}

void FactBase::value(std::string_view key, std::string_view field, std::string_view text) {
  writable("FactBase::value");
  const std::uint32_t entityRow = entityOf(key);
  if (entityRow == none()) throw refused("a value on no entity:", key);
  const std::uint32_t fieldRow = fieldNamed(kindName(entityKind_[entityRow]), field);
  if (fieldRow == none()) throw refused("a field its kind does not declare:", field);
  if (!written_.insert((static_cast<std::uint64_t>(entityRow) << 32) | fieldRow).second) {
    throw refused("a field written twice:", std::string(key) + " " + std::string(field));
  }
  const std::uint32_t id = names_.intern(text);
  valueEntity_.push(entityRow);
  valueField_.push(fieldRow);
  valueText_.push(id);
}

std::uint32_t FactBase::relation(std::string_view kind, std::string_view from, std::string_view to,
                                 std::string_view qualifier) {
  writable("FactBase::relation");
  const std::uint32_t kindRow = word(kRelation, kind);
  if (kindRow == none()) throw refused("an undeclared relation kind:", kind);
  const std::uint32_t f = names_.intern(from);
  const std::uint32_t t = names_.intern(to);
  const std::uint32_t q = qualifier.empty() ? none() : names_.intern(qualifier);
  relationFrom_.push(f);
  relationTo_.push(t);
  relationQualifier_.push(q);
  return relationKind_.push(kindRow);
}

std::uint32_t FactBase::finding(std::string_view code, std::string_view severity, std::string_view subject,
                                const std::vector<std::string_view>& bound, std::string_view message,
                                std::string_view place) {
  writable("FactBase::finding");
  for (const std::string_view k : bound) bound_.push(names_.intern(k));
  findingBoundFirst_.push(bound_.size());  // one past its last bound key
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
  const std::uint32_t nodes = names_.size();
  forward_.assign(relationKinds(), drift::core::memory::Csr());
  backward_.assign(relationKinds(), drift::core::memory::Csr());
  for (std::uint32_t k = 0; k < relationKinds(); ++k) {
    drift::core::memory::Column<std::uint32_t> ends;
    drift::core::memory::Column<std::uint32_t> rows;
    for (std::uint32_t r = 0; r < relations(); ++r) {
      if (relationKind_[r] != k) continue;
      ends.push(relationFrom_[r]);
      rows.push(r);
    }
    forward_[k].build(nodes, ends, rows);
    ends.reset();
    rows.reset();
    for (std::uint32_t r = 0; r < relations(); ++r) {
      if (relationKind_[r] != k) continue;
      ends.push(relationTo_[r]);
      rows.push(r);
    }
    backward_[k].build(nodes, ends, rows);
  }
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

drift::core::memory::CsrRange FactBase::range(const std::vector<drift::core::memory::Csr>& index, std::uint32_t relationKind,
                                 std::uint32_t name) {
  if (relationKind >= index.size() || name == none() || name >= index[relationKind].nodes()) return {};
  return index[relationKind].targets(name);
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
  const std::uint32_t first = finding == 0 ? 0 : findingBoundFirst_[finding - 1];
  std::vector<std::string_view> out;
  for (std::uint32_t b = first; b < findingBoundFirst_[finding]; ++b) out.push_back(names_.view(bound_[b]));
  return out;
}

std::string_view FactBase::message(std::uint32_t finding) const { return names_.view(findingMessage_[finding]); }

std::string_view FactBase::place(std::uint32_t finding) const { return names_.view(findingPlace_[finding]); }

}  // namespace facts
}  // namespace core
}  // namespace drift
