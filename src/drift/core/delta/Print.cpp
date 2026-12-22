#include "drift/core/delta/Print.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>

#include "drift/core/delta/FieldHash.hpp"
#include "drift/core/delta/FindingCauses.hpp"
#include "drift/core/delta/PlaceText.hpp"
#include "drift/core/facts/Frame.hpp"

namespace drift {
namespace core {
namespace delta {

namespace facts = drift::core::facts;

Print::Print(const facts::FactBase& facts)
    : names_(facts.names()), tool_(facts.frame().tool), engine_(facts.frame().engine) {
  // the base's texts copied once: every key, kind, field and relation end below is the base's own id, so nothing is
  // hashed into a table again (DS-1036)
  if (!facts.sealed()) throw std::invalid_argument("a print is taken from a sealed fact base");
  constexpr NameId none = drift::core::memory::Strings::none();
  std::vector<std::uint64_t> textHash(names_.size());  // each text hashed once, however many fields hold it
  std::vector<bool> hashed(names_.size(), false);
  const auto hashOf = [&](NameId id) {
    if (id == none) return FieldHash::text("");
    if (!hashed[id]) textHash[id] = FieldHash::text(names_.view(id)), hashed[id] = true;
    return textHash[id];
  };
  std::vector<std::uint64_t> fileHash(names_.size());  // a cosmetic text's file, hashed once (DS-1157)
  std::vector<bool> fileHashed(names_.size(), false);
  const auto fileHashOf = [&](NameId id) {
    if (id == none) return FieldHash::text("");
    if (!fileHashed[id]) fileHash[id] = FieldHash::text(PlaceText::file(names_.view(id))), fileHashed[id] = true;
    return fileHash[id];
  };
  std::vector<bool> fieldCosmetic(facts.fields());
  std::vector<bool> fieldRestated(facts.fields());  // another field told again: no change of its own (DS-1206)
  for (std::uint32_t f = 0; f < facts.fields(); ++f) {
    fieldCosmetic[f] = facts.classOf(f) == facts::FieldClass::Cosmetic;
    fieldRestated[f] = facts.classOf(f) == facts::FieldClass::Restated;
  }

  const std::uint32_t n = facts.entities();
  key_.reserve(n), kind_.reserve(n), parent_.reserve(n), content_.reserve(n), cosmetic_.reserve(n);
  fieldBegin_.reserve(n + 1);
  std::vector<std::tuple<std::string_view, std::uint32_t, NameId>> fields;  // name, field row, text id
  for (std::uint32_t e = 0; e < n; ++e) {
    const std::uint32_t kind = facts.kindOf(e);
    key_.push_back(facts.keyId(e));
    kind_.push_back(facts.kindNameId(kind));
    parent_.push_back(facts.parentKeyId(e));
    fields.clear();
    for (const auto& [field, text] : facts.valueIds(e)) fields.emplace_back(facts.fieldName(field), field, text);
    std::sort(fields.begin(), fields.end());
    // FieldHash::of over content and over cosmetic, in one pass: the same chains, each text hashed once
    const std::uint64_t kindHash = hashOf(kind_.back());
    std::uint64_t content = kindHash, cosmetic = kindHash;
    fieldBegin_.push_back(static_cast<std::uint32_t>(fieldName_.size()));
    for (const auto& [name, field, text] : fields) {
      if (fieldRestated[field]) continue;
      const std::uint64_t textHash = hashOf(text);
      std::uint64_t& chain = fieldCosmetic[field] ? cosmetic : content;
      // a place counts by its file: one that only shifts line or column is not moved (DS-1157)
      const std::uint64_t said = fieldCosmetic[field] ? fileHashOf(text) : textHash;
      chain = FieldHash::mix(FieldHash::mix(chain, hashOf(facts.fieldNameId(field))), said);
      if (!fieldCosmetic[field]) fieldName_.push_back(facts.fieldNameId(field)), fieldHash_.push_back(textHash);
    }
    content_.push_back(FieldHash::mix(content, hashOf(parent_.back())));
    cosmetic_.push_back(cosmetic);
  }
  fieldBegin_.push_back(static_cast<std::uint32_t>(fieldName_.size()));
  relation_.reserve(facts.relations());
  for (std::uint32_t r = 0; r < facts.relations(); ++r) {
    const std::uint32_t kind = facts.relationKindOf(r);
    relation_.emplace_back(facts.relationKindNameId(kind), facts.fromId(r), facts.toId(r), facts.qualifierId(r), facts.derived(kind));
  }
  finding_.reserve(facts.findings());
  std::vector<std::string_view> bound;
  for (std::uint32_t f = 0; f < facts.findings(); ++f) {
    bound.clear();
    for (const NameId key : facts.boundIds(f)) bound.push_back(names_.view(key));
    finding_.push_back({facts.codeId(f), facts.severityId(f), facts.subjectId(f), facts.messageId(f), names_.intern(joined(bound))});
  }
}

void Print::append(std::string& out_joined, std::string_view key) {
  out_joined.append(std::to_string(key.size())).push_back(':');  // its length first: a key may hold any byte
  out_joined.append(key);
}

std::string Print::joined(std::vector<std::string_view> keys) {
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  std::string out;
  for (const std::string_view key : keys) append(out, key);
  return out;
}

std::vector<std::string> Print::split(std::string_view text) {
  std::vector<std::string> out;
  for (std::size_t at = 0; at < text.size();) {
    const std::size_t colon = text.find(':', at);
    const std::size_t size = std::stoul(std::string(text.substr(at, colon - at)));
    out.emplace_back(text.substr(colon + 1, size));
    at = colon + 1 + size;
  }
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
  static constexpr NameId none = drift::core::memory::Strings::none();  // static: MSVC asks a capture for a local one
  const auto parentOf = [](const Print& p, std::size_t row) {
    return p.parent_[row] == none ? std::string_view() : p.names_.view(p.parent_[row]);  // none at the top
  };
  if (parentOf(before, b) != parentOf(after, a)) out.emplace_back("parent");
  std::sort(out.begin(), out.end());
  return out;
}

ModelDelta Print::diff(const Print& before, const Print& after) { return between(before, after, nullptr); }

ModelDelta Print::diff(const Print& before, const Print& after, const Correspondence& correspondence) {
  return between(before, after, &correspondence);
}

ModelDelta Print::between(const Print& before, const Print& after, const Correspondence* correspondence) {
  constexpr std::uint32_t none = drift::core::memory::Strings::none();
  drift::core::memory::Strings joint(before.names_);  // before's ids stay; after's are put beside them
  const auto absorbed = joint.absorb(after.names_);
  const auto toJoint = [&](NameId id) { return id == none ? none : absorbed[id]; };  // none (no parent, no qualifier) stays none
  const auto text = [&](NameId id) { return id == none ? std::string() : std::string(joint.view(id)); };
  ModelDelta delta;

  std::vector<std::uint32_t> afterRow(joint.size(), none);
  for (std::uint32_t a = 0; a < after.key_.size(); ++a) afterRow[toJoint(after.key_[a])] = a;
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
  for (const auto& [k, f, t, q, d] : after.relation_) is.emplace_back(toJoint(k), toJoint(f), toJoint(t), toJoint(q), d);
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

  // findings: before's subject and bound keys carried to the keys after where the ladder paired them (DS-1040)
  std::vector<Finding> wasF = before.finding_, isF;
  if (correspondence != nullptr) {
    const auto carried = [&](NameId id) {
      if (id == none) return id;
      const auto after = correspondence->followed(joint.view(id));
      return after ? joint.intern(std::string(*after)) : id;
    };
    for (Finding& f : wasF) {
      f[2] = carried(f[2]);
      if (f[4] == none) continue;
      const std::vector<std::string> keys = split(joint.view(f[4]));
      std::vector<std::string> followed;  // held: the views below read them
      followed.reserve(keys.size());
      for (const std::string& key : keys) {
        const auto after = correspondence->followed(key);
        followed.push_back(after ? std::string(*after) : key);
      }
      f[4] = joint.intern(joined({followed.begin(), followed.end()}));  // sorted again: renamed keys sort otherwise
    }
  }
  isF.reserve(after.finding_.size());
  for (const Finding& f : after.finding_) isF.push_back({toJoint(f[0]), toJoint(f[1]), toJoint(f[2]), toJoint(f[3]), toJoint(f[4])});
  findingsBetween(std::move(wasF), std::move(isF), joint, delta);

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
    return std::tie(x.code, x.subject, x.bound, x.severity, x.message, x.wasSeverity, x.wasMessage) <
           std::tie(y.code, y.subject, y.bound, y.severity, y.message, y.wasSeverity, y.wasMessage);
  };
  for (auto* list : {&delta.findingsAdded, &delta.findingsRemoved, &delta.findingsChanged})
    std::sort(list->begin(), list->end(), byFinding);
  FindingCauses::attribute(delta, drift::core::facts::Frame{before.tool_, before.engine_, "", {}},
                           drift::core::facts::Frame{after.tool_, after.engine_, "", {}});
  return delta;
}

void Print::findingsBetween(std::vector<Finding> was, std::vector<Finding> is, drift::core::memory::Strings& joint,
                            ModelDelta& out_delta) {
  constexpr NameId none = drift::core::memory::Strings::none();
  const auto text = [&](NameId id) { return id == none ? std::string() : std::string(joint.view(id)); };
  // a finding is (code, subject, bound); what it says is (severity, message): sorted by what it is, then by what it says
  const auto order = [](const Finding& x, const Finding& y) {
    return std::tie(x[0], x[2], x[4], x[1], x[3]) < std::tie(y[0], y[2], y[4], y[1], y[3]);
  };
  const auto same = [](const Finding& x, const Finding& y) { return x[0] == y[0] && x[2] == y[2] && x[4] == y[4]; };
  std::sort(was.begin(), was.end(), order), std::sort(is.begin(), is.end(), order);
  const auto changeOf = [&](const Finding& f) {
    return FindingChange{text(f[0]), text(f[1]), text(f[2]), text(f[3]), split(f[4] == none ? std::string_view() : joint.view(f[4]))};
  };
  const auto put = [](std::vector<FindingChange>& list, FindingChange change) {  // the same change once, counted
    if (!list.empty() && std::tie(list.back().code, list.back().subject, list.back().bound, list.back().severity,
                                  list.back().message, list.back().wasSeverity, list.back().wasMessage) ==
                             std::tie(change.code, change.subject, change.bound, change.severity, change.message,
                                      change.wasSeverity, change.wasMessage))
      ++list.back().count;
    else
      list.push_back(std::move(change));
  };
  for (std::size_t i = 0, j = 0; i < was.size() || j < is.size();) {
    const Finding& f = (j == is.size() || (i < was.size() && order(was[i], is[j]))) ? was[i] : is[j];
    std::vector<Finding> before, after;  // this finding's, each sorted by what it says
    while (i < was.size() && same(was[i], f)) before.push_back(was[i++]);
    while (j < is.size() && same(is[j], f)) after.push_back(is[j++]);
    std::vector<Finding> gone, come;  // what is said on one side only
    std::set_difference(before.begin(), before.end(), after.begin(), after.end(), std::back_inserter(gone), order);
    std::set_difference(after.begin(), after.end(), before.begin(), before.end(), std::back_inserter(come), order);
    const std::size_t paired = std::min(gone.size(), come.size());
    for (std::size_t k = 0; k < paired; ++k) {  // the same finding, said otherwise
      FindingChange change = changeOf(come[k]);
      change.wasSeverity = text(gone[k][1]), change.wasMessage = text(gone[k][3]);
      put(out_delta.findingsChanged, std::move(change));
    }
    for (std::size_t k = paired; k < come.size(); ++k) put(out_delta.findingsAdded, changeOf(come[k]));
    for (std::size_t k = paired; k < gone.size(); ++k) put(out_delta.findingsRemoved, changeOf(gone[k]));
  }
}

}  // namespace delta
}  // namespace core
}  // namespace drift
