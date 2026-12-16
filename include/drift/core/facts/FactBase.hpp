#ifndef DRIFTCORE_FACTS_FACTBASE_HPP
#define DRIFTCORE_FACTS_FACTBASE_HPP

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/facts/Containment.hpp"
#include "drift/core/facts/FieldClass.hpp"
#include "drift/core/facts/Frame.hpp"
#include "drift/core/facts/Perspective.hpp"
#include "drift/core/facts/Values.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/CsrRange.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace facts {

/// One version of a model as facts (DS-1035, REQ-01301-1), in the shape every drift tool fills and every reader of a
/// model reads without knowing the tool. It names no kind, relation or field: the tool declares each word first, with
/// what a reader must know of it, then writes entities by their text keys inside their parents, relations between
/// keys, fields and findings, and seals it once; then it is read. Every text is held once in names(), so two bases
/// are put into one id space with Strings::absorb; ids are the run's and are never compared across versions.
/// Writing after seal(), and reading children or relations before it, is a misuse (drift::core::memory::Misuse).
class FactBase {
 public:
  static constexpr std::uint32_t none() noexcept { return drift::core::memory::Strings::none(); }

  /// A kind of entity, with its perspective and the shape of its entities' children; its row. Declaring it again the
  /// same way gives the same row; another way is std::invalid_argument naming it.
  std::uint32_t kind(std::string_view name, Perspective perspective, Containment children);
  /// A kind of relation, and whether the tool makes it from other facts rather than reading it written; its row.
  std::uint32_t relationKind(std::string_view name, bool derived);
  /// A field the entities of a declared kind may carry, with its class there: one name may be of one class on one kind
  /// and of another on another (a message's derived type, an attribute's written one). Its row.
  std::uint32_t field(std::string_view kind, std::string_view name, FieldClass fieldClass);

  /// An entity: its key, unique in the version, its declared kind, and its parent's key ("" at the top), which the
  /// version may hold no entity for. Its row. A key twice or an undeclared kind is std::invalid_argument.
  std::uint32_t entity(std::string_view key, std::string_view kind, std::string_view parent);
  /// The same by the kind's row, as kind() or kindNamed() gave it, so the kind is not looked up again (DS-1056). A row
  /// past the kinds is std::invalid_argument; a key twice is, as above.
  std::uint32_t entity(std::string_view key, std::uint32_t kind, std::string_view parent);
  /// A field's text on the entity of `key`: an unknown key, a field its kind does not declare or a field twice is
  /// std::invalid_argument.
  void value(std::string_view key, std::string_view field, std::string_view text);
  /// The same by rows, for a tool writing many values (DS-1036): the entity's row as entity() gave it and a field of
  /// its kind as fieldOf() gives it, so no key is looked up again. A row past the base's or a field of another kind is
  /// std::invalid_argument; a field twice is, as above.
  void value(std::uint32_t entity, std::uint32_t field, std::string_view text);
  /// A relation of a declared kind between two keys as written, either perhaps no entity, with what qualifies the pair
  /// ("" when nothing does); the same one twice is kept twice. Its row.
  std::uint32_t relation(std::string_view kind, std::string_view from, std::string_view to, std::string_view qualifier);
  /// The same by the relation kind's row, as relationKind() or relationKindNamed() gave it (DS-1056). A row past the
  /// relation kinds is std::invalid_argument.
  std::uint32_t relation(std::uint32_t kind, std::string_view from, std::string_view to, std::string_view qualifier);
  /// A finding as the tool gives it: its code, severity, subject's key ("" when about no entity), the keys it binds,
  /// its message and its place. Its row.
  std::uint32_t finding(std::string_view code, std::string_view severity, std::string_view subject,
                        const std::vector<std::string_view>& bound, std::string_view message, std::string_view place);
  /// What the version was read in.
  void frame(Frame frame);
  /// Builds the children and the relations both ways, once; then the base is read, not written.
  void seal();
  bool sealed() const noexcept { return sealed_; }

  /// Every text the base holds, once: a name's id is its id in every answer below.
  const drift::core::memory::Strings& names() const noexcept { return names_; }

  /// The row of a declared word, by its name; none() when the tool declared none.
  std::uint32_t kindNamed(std::string_view name) const noexcept { return rowOf(kindOfName_, names_.find(name)); }
  std::uint32_t relationKindNamed(std::string_view name) const noexcept { return rowOf(relationKindOfName_, names_.find(name)); }
  std::uint32_t fieldNamed(std::string_view kind, std::string_view name) const noexcept;
  /// A field of the kind of that row, by its name; none() when the kind declares none.
  std::uint32_t fieldOf(std::uint32_t kind, std::string_view name) const noexcept;

  std::uint32_t kinds() const noexcept { return kindName_.size(); }
  std::string_view kindName(std::uint32_t kind) const;
  Perspective perspectiveOf(std::uint32_t kind) const;
  Containment childrenOf(std::uint32_t kind) const;
  std::uint32_t relationKinds() const noexcept { return relationName_.size(); }
  std::string_view relationKindName(std::uint32_t relationKind) const;
  bool derived(std::uint32_t relationKind) const;
  std::uint32_t fields() const noexcept { return fieldName_.size(); }
  std::string_view fieldName(std::uint32_t field) const;
  std::uint32_t fieldKindOf(std::uint32_t field) const;
  FieldClass classOf(std::uint32_t field) const;

  std::uint32_t entities() const noexcept { return entityKey_.size(); }
  /// The entity of a key; none() when the version holds none.
  std::uint32_t entityOf(std::string_view key) const noexcept;
  std::string_view key(std::uint32_t entity) const;
  std::uint32_t kindOf(std::uint32_t entity) const;
  /// The parent's key as written; "" at the top.
  std::string_view parentKey(std::uint32_t entity) const;
  /// The parent's entity; none() at the top or when the version holds no entity of that key.
  std::uint32_t parentOf(std::uint32_t entity) const;
  /// The entities inside it, in the order they were written.
  drift::core::memory::CsrRange children(std::uint32_t entity) const;
  /// Its fields as (field, text), in the order written: read in place, nothing copied (DS-1208).
  Values values(std::uint32_t entity) const;
  std::optional<std::string_view> valueOf(std::uint32_t entity, std::string_view field) const;

  std::uint32_t relations() const noexcept { return relationKind_.size(); }
  std::uint32_t relationKindOf(std::uint32_t relation) const;
  std::string_view from(std::uint32_t relation) const;
  std::string_view to(std::uint32_t relation) const;
  std::string_view qualifier(std::uint32_t relation) const;
  /// The relations of a kind from a key, then to a key: relation rows, in the order written.
  drift::core::memory::CsrRange outgoing(std::uint32_t relationKind, std::string_view key) const;
  drift::core::memory::CsrRange incoming(std::uint32_t relationKind, std::string_view key) const;

  std::uint32_t findings() const noexcept { return findingCode_.size(); }
  std::string_view code(std::uint32_t finding) const;
  std::string_view severity(std::uint32_t finding) const;
  std::string_view subject(std::uint32_t finding) const;
  std::vector<std::string_view> boundKeys(std::uint32_t finding) const;
  std::string_view message(std::uint32_t finding) const;
  /// The ids in names() of the texts above (DS-1036), for a reader that copies names() once and compares by id, as the
  /// delta's print does; none() where the text is "" (no parent, no qualifier, no subject).
  std::uint32_t kindNameId(std::uint32_t kind) const { return kindName_[kind]; }
  std::uint32_t fieldNameId(std::uint32_t field) const { return fieldName_[field]; }
  std::uint32_t relationKindNameId(std::uint32_t relationKind) const { return relationName_[relationKind]; }
  std::uint32_t keyId(std::uint32_t entity) const { return entityKey_[entity]; }
  std::uint32_t parentKeyId(std::uint32_t entity) const { return entityParentKey_[entity]; }
  /// An entity's fields as (field, text id), in the order written.
  std::vector<std::pair<std::uint32_t, std::uint32_t>> valueIds(std::uint32_t entity) const;
  std::uint32_t fromId(std::uint32_t relation) const { return relationFrom_[relation]; }
  std::uint32_t toId(std::uint32_t relation) const { return relationTo_[relation]; }
  std::uint32_t qualifierId(std::uint32_t relation) const { return relationQualifier_[relation]; }
  std::uint32_t codeId(std::uint32_t finding) const { return findingCode_[finding]; }
  std::uint32_t severityId(std::uint32_t finding) const { return findingSeverity_[finding]; }
  std::uint32_t subjectId(std::uint32_t finding) const { return findingSubject_[finding]; }
  std::uint32_t messageId(std::uint32_t finding) const { return findingMessage_[finding]; }
  std::vector<std::uint32_t> boundIds(std::uint32_t finding) const;
  std::string_view place(std::uint32_t finding) const;

  const Frame& frame() const noexcept { return frame_; }

 private:
  void writable(const char* where) const noexcept;
  std::string_view text(std::uint32_t id) const noexcept;
  std::uint32_t fieldOfKind(std::uint32_t kindRow, std::uint32_t name) const noexcept;  ///< walks the kind's field list
  /// The row a name id holds in a column by name id, or none when it holds none.
  static std::uint32_t rowOf(const drift::core::memory::Column<std::uint32_t>& byName, std::uint32_t name) noexcept;
  /// Sets the row a name id holds, growing the column by name id with none up to it.
  static void setRow(drift::core::memory::Column<std::uint32_t>& out_byName, std::uint32_t name, std::uint32_t row);
  static std::invalid_argument refused(const char* what, std::string_view name);  ///< the error that names it
  /// The relation rows of one kind among a name's, which seal keeps grouped by kind.
  drift::core::memory::CsrRange range(const drift::core::memory::Csr& index, std::uint32_t relationKind, std::uint32_t name) const;

  drift::core::memory::Strings names_;
  drift::core::memory::Column<std::uint8_t> kindPerspective_;
  drift::core::memory::Column<std::uint8_t> kindChildren_;
  drift::core::memory::Column<std::uint32_t> kindName_;
  drift::core::memory::Column<std::uint32_t> kindFirstField_;
  drift::core::memory::Column<std::uint32_t> kindOfName_;
  drift::core::memory::Column<std::uint32_t> relationName_;
  drift::core::memory::Column<std::uint8_t> relationDerived_;
  drift::core::memory::Column<std::uint32_t> relationKindOfName_;
  drift::core::memory::Column<std::uint32_t> fieldName_;
  drift::core::memory::Column<std::uint8_t> fieldClass_;
  drift::core::memory::Column<std::uint32_t> fieldKind_;
  drift::core::memory::Column<std::uint32_t> fieldNext_;
  drift::core::memory::Column<std::uint32_t> entityKey_;
  drift::core::memory::Column<std::uint32_t> entityKind_;
  drift::core::memory::Column<std::uint32_t> entityParentKey_;
  drift::core::memory::Column<std::uint32_t> entityParent_;
  drift::core::memory::Column<std::uint32_t> entityOfName_;
  drift::core::memory::Column<std::uint32_t> valueEntity_;
  drift::core::memory::Column<std::uint32_t> valueField_;
  drift::core::memory::Column<std::uint32_t> valueText_;
  drift::core::memory::Csr valuesOf_;
  drift::core::memory::Column<std::uint32_t> entityLastValue_;
  drift::core::memory::Column<std::uint32_t> valueBefore_;
  drift::core::memory::Column<std::uint32_t> relationKind_;
  drift::core::memory::Column<std::uint32_t> relationFrom_;
  drift::core::memory::Column<std::uint32_t> relationTo_;
  drift::core::memory::Column<std::uint32_t> relationQualifier_;
  drift::core::memory::Column<std::uint32_t> findingCode_;
  drift::core::memory::Column<std::uint32_t> findingSeverity_;
  drift::core::memory::Column<std::uint32_t> findingSubject_;
  drift::core::memory::Column<std::uint32_t> findingMessage_;
  drift::core::memory::Column<std::uint32_t> findingPlace_;
  drift::core::memory::Column<std::uint32_t> findingBoundEnd_;
  drift::core::memory::Column<std::uint32_t> bound_;
  drift::core::memory::Csr children_;
  drift::core::memory::Csr forward_;
  drift::core::memory::Csr backward_;
  Frame frame_;
  bool sealed_ = false;
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_FACTBASE_HPP
