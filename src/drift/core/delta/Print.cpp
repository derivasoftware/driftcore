#include "drift/core/delta/Print.hpp"

#include <algorithm>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "drift/core/delta/FieldHash.hpp"

namespace drift {
namespace core {
namespace delta {

namespace facts = drift::core::facts;

Print::Print(const facts::FactBase& facts) {
  if (!facts.sealed()) throw std::invalid_argument("a print is taken from a sealed fact base");
  // per field and kind of this base, once: its name here, the hash of its name, its class
  std::vector<NameId> fieldHere(facts.fields());
  std::vector<std::uint64_t> fieldNameHash(facts.fields());
  std::vector<bool> fieldCosmetic(facts.fields());
  for (std::uint32_t f = 0; f < facts.fields(); ++f) {
    fieldHere[f] = names_.intern(facts.fieldName(f));
    fieldNameHash[f] = FieldHash::text(facts.fieldName(f));
    fieldCosmetic[f] = facts.classOf(f) == facts::FieldClass::Cosmetic;
  }
  std::vector<NameId> kindHere(facts.kinds());
  std::vector<std::uint64_t> kindHash(facts.kinds());
  for (std::uint32_t k = 0; k < facts.kinds(); ++k) kindHere[k] = names_.intern(facts.kindName(k)), kindHash[k] = FieldHash::text(facts.kindName(k));

  const std::uint32_t n = facts.entities();
  key_.reserve(n), kind_.reserve(n), parent_.reserve(n), content_.reserve(n), cosmetic_.reserve(n);
  fieldBegin_.reserve(n + 1);
  std::vector<std::tuple<std::string_view, std::uint32_t, std::string_view>> fields;  // name, field row, text
  for (std::uint32_t e = 0; e < n; ++e) {
    const std::string_view parent = facts.parentKey(e);
    const std::uint32_t kind = facts.kindOf(e);
    key_.push_back(names_.intern(facts.key(e)));
    kind_.push_back(kindHere[kind]);
    parent_.push_back(names_.intern(parent));
    fields.clear();
    for (const auto& [field, text] : facts.values(e)) fields.emplace_back(facts.fieldName(field), field, text);
    std::sort(fields.begin(), fields.end());
    // FieldHash::of over content and over cosmetic, in one pass: the same chains, each text hashed once
    std::uint64_t content = kindHash[kind], cosmetic = kindHash[kind];
    fieldBegin_.push_back(static_cast<std::uint32_t>(fieldName_.size()));
    for (const auto& [name, field, text] : fields) {
      const std::uint64_t textHash = FieldHash::text(text);
      std::uint64_t& chain = fieldCosmetic[field] ? cosmetic : content;
      chain = FieldHash::mix(FieldHash::mix(chain, fieldNameHash[field]), textHash);
      if (!fieldCosmetic[field]) fieldName_.push_back(fieldHere[field]), fieldHash_.push_back(textHash);
    }
    content_.push_back(FieldHash::mix(content, FieldHash::text(parent)));
    cosmetic_.push_back(cosmetic);
  }
  fieldBegin_.push_back(static_cast<std::uint32_t>(fieldName_.size()));
  relation_.reserve(facts.relations());
  for (std::uint32_t r = 0; r < facts.relations(); ++r) {
    const std::uint32_t kind = facts.relationKindOf(r);
    relation_.emplace_back(names_.intern(facts.relationKindName(kind)), names_.intern(facts.from(r)), names_.intern(facts.to(r)),
                           names_.intern(facts.qualifier(r)), facts.derived(kind));
  }
  finding_.reserve(facts.findings());
  std::string bound;
  for (std::uint32_t f = 0; f < facts.findings(); ++f) {
    bound.clear();
    for (const std::string_view key : facts.boundKeys(f)) bound.append(key).push_back('\x1f');
    finding_.push_back({names_.intern(facts.code(f)), names_.intern(facts.severity(f)), names_.intern(facts.subject(f)),
                        names_.intern(facts.message(f)), names_.intern(bound)});
  }
}

std::vector<std::string> Print::split(std::string_view joined) {
  std::vector<std::string> out;
  std::size_t start = 0;
  for (std::size_t end; (end = joined.find('\x1f', start)) != std::string_view::npos; start = end + 1)
    out.emplace_back(joined.substr(start, end - start));
  return out;
}

std::vector<std::string> Print::fieldsChanged(const Print& before, std::size_t b, const Print& after, std::size_t a) {
  std::vector<std::string> out;
  std::uint32_t i = before.fieldBegin_[b], j = after.fieldBegin_[a];
  const std::uint32_t iEnd = before.fieldBegin_[b + 1], jEnd = after.fieldBegin_[a + 1];
  while (i < iEnd || j < jEnd) {
    const std::string_view x = i < iEnd ? before.names_.view(before.fieldName_[i]) : std::string_view();
    const std::string_view y = j < jEnd ? after.names_.view(after.fieldName_[j]) : std::string_view();
    if (j == jEnd || (i < iEnd && x < y)) {
      out.emplace_back(x), ++i;  // gone
    } else if (i == iEnd || y < x) {
      out.emplace_back(y), ++j;  // appeared
    } else {
      if (before.fieldHash_[i] != after.fieldHash_[j]) out.emplace_back(x);
      ++i, ++j;
    }
  }
  if (before.names_.view(before.kind_[b]) != after.names_.view(after.kind_[a])) out.emplace_back("kind");
  if (before.names_.view(before.parent_[b]) != after.names_.view(after.parent_[a])) out.emplace_back("parent");
  std::sort(out.begin(), out.end());
  return out;
}

ModelDelta Print::diff(const Print& before, const Print& after) {
  constexpr std::uint32_t none = drift::core::memory::Strings::none();
  drift::core::memory::Strings joint(before.names_);  // before's ids stay; after's are put beside them
  const auto toJoint = joint.absorb(after.names_);
  const auto text = [&](NameId id) { return std::string(joint.view(id)); };
  ModelDelta delta;

  std::vector<std::uint32_t> afterRow(joint.size(), none);
  for (std::uint32_t a = 0; a < after.key_.size(); ++a) afterRow[toJoint[after.key_[a]]] = a;
  std::vector<bool> matched(after.key_.size(), false);
  for (std::uint32_t b = 0; b < before.key_.size(); ++b) {
    const std::uint32_t a = afterRow[before.key_[b]];
    if (a == none) {
      delta.removed.push_back(text(before.key_[b]));
      continue;
    }
    matched[a] = true;
    if (before.content_[b] != after.content_[a])
      delta.changed.push_back({text(before.key_[b]), std::string(after.names_.view(after.kind_[a])), fieldsChanged(before, b, after, a)});
    else if (before.cosmetic_[b] != after.cosmetic_[a])
      delta.moved.push_back(text(before.key_[b]));
  }
  for (std::uint32_t a = 0; a < after.key_.size(); ++a)
    if (!matched[a]) delta.added.push_back(std::string(after.names_.view(after.key_[a])));

  // relations: counted multisets, compared in the joint id space
  std::vector<Relation> was = before.relation_, is;
  is.reserve(after.relation_.size());
  for (const auto& [k, f, t, q, d] : after.relation_) is.emplace_back(toJoint[k], toJoint[f], toJoint[t], toJoint[q], d);
  std::sort(was.begin(), was.end()), std::sort(is.begin(), is.end());
  const auto relationOf = [&](const Relation& r, std::uint32_t count) {
    return RelationChange{text(std::get<0>(r)), text(std::get<1>(r)), text(std::get<2>(r)), text(std::get<3>(r)), std::get<4>(r), count};
  };
  for (std::size_t i = 0, j = 0; i < was.size() || j < is.size();) {
    const Relation& r = (j == is.size() || (i < was.size() && was[i] < is[j])) ? was[i] : is[j];
    std::uint32_t inWas = 0, inIs = 0;
    while (i < was.size() && was[i] == r) ++i, ++inWas;
    while (j < is.size() && is[j] == r) ++j, ++inIs;
    if (inIs > inWas) delta.relationsAdded.push_back(relationOf(r, inIs - inWas));
    if (inWas > inIs) delta.relationsRemoved.push_back(relationOf(r, inWas - inIs));
  }

  std::vector<Finding> wasF = before.finding_, isF;
  isF.reserve(after.finding_.size());
  for (const Finding& f : after.finding_) isF.push_back({toJoint[f[0]], toJoint[f[1]], toJoint[f[2]], toJoint[f[3]], toJoint[f[4]]});
  std::sort(wasF.begin(), wasF.end()), std::sort(isF.begin(), isF.end());
  const auto findingOf = [&](const Finding& f, std::uint32_t count) {
    return FindingChange{text(f[0]), text(f[1]), text(f[2]), text(f[3]), split(joint.view(f[4])), count};
  };
  for (std::size_t i = 0, j = 0; i < wasF.size() || j < isF.size();) {
    const Finding& f = (j == isF.size() || (i < wasF.size() && wasF[i] < isF[j])) ? wasF[i] : isF[j];
    std::uint32_t inWas = 0, inIs = 0;
    while (i < wasF.size() && wasF[i] == f) ++i, ++inWas;
    while (j < isF.size() && isF[j] == f) ++j, ++inIs;
    if (inIs > inWas) delta.findingsAdded.push_back(findingOf(f, inIs - inWas));
    if (inWas > inIs) delta.findingsRemoved.push_back(findingOf(f, inWas - inIs));
  }

  // byte order of the keys, so one pair of versions gives one delta byte for byte
  std::sort(delta.added.begin(), delta.added.end());
  std::sort(delta.removed.begin(), delta.removed.end());
  std::sort(delta.moved.begin(), delta.moved.end());
  std::sort(delta.changed.begin(), delta.changed.end(), [](const EntityChange& x, const EntityChange& y) { return x.key < y.key; });
  const auto byRelation = [](const RelationChange& x, const RelationChange& y) {
    return std::tie(x.kind, x.from, x.to, x.qualifier, x.derived) < std::tie(y.kind, y.from, y.to, y.qualifier, y.derived);
  };
  std::sort(delta.relationsAdded.begin(), delta.relationsAdded.end(), byRelation);
  std::sort(delta.relationsRemoved.begin(), delta.relationsRemoved.end(), byRelation);
  const auto byFinding = [](const FindingChange& x, const FindingChange& y) {
    return std::tie(x.code, x.severity, x.subject, x.message, x.bound) < std::tie(y.code, y.severity, y.subject, y.message, y.bound);
  };
  std::sort(delta.findingsAdded.begin(), delta.findingsAdded.end(), byFinding);
  std::sort(delta.findingsRemoved.begin(), delta.findingsRemoved.end(), byFinding);
  return delta;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
