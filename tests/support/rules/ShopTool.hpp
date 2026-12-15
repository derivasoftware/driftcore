#ifndef DRIFT_CORE_TEST_RULES_SHOPTOOL_HPP
#define DRIFT_CORE_TEST_RULES_SHOPTOOL_HPP

// A tool a test writes by hand, lending the rule engine its seams (drift::core::rules, DS-1201 T4): a small "shop"
// domain on the core's kind table, its own catalogue with codes of its own (none of DriftSpec's), the names it
// resolves, the places it read, and an Output that keeps what it is handed. What a real tool lends, in plain maps.

#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeId.hpp"
#include "drift/core/finding/CodeRow.hpp"
#include "drift/core/finding/SeverityId.hpp"
#include "drift/core/finding/SeverityTable.hpp"
#include "drift/core/kind/KindTable.hpp"
#include "drift/core/rules/Checks.hpp"
#include "drift/core/rules/IDomain.hpp"
#include "drift/core/rules/INames.hpp"
#include "drift/core/rules/IOutput.hpp"
#include "drift/core/rules/IPlaces.hpp"
#include "drift/core/rules/RuleCode.hpp"

namespace drift {
namespace core {
namespace test {

/// The shop's domain on the core's kind table: shop:item and shop:basket are static, shop:checkout dynamic, shop:rule logic, and
/// shop:policy a static kind with a lifecycle; shop:aisle holds items. `holds` joins a shop:aisle to what is static;
/// `price` is an open field and `currency` a closed one, `aisles` a list of names, and tag.* a family of fields; a policy's identity is written POL-7; a rule is a warning when its `level` is `advisory`; names
/// under `vendor::` lie in a spec the shop did not read.
class ShopDomain : public rules::IDomain {
 public:
  ShopDomain() : kinds_(kind::KindTable::entities()) {
    kinds_.add("shop:item", "static", {"price", "currency"});
    kinds_.add("shop:basket", "static");
    kinds_.add("shop:aisle", "static");
    kinds_.add("shop:checkout", "dynamic");
    kinds_.add("shop:policy", "static", {"level"}, {"lifecycle"});
    kinds_.add("shop:rule", "logic", {"level"});  // a rule the shop states, which a table may list (DS-1201 T4-2)
  }
  bool isKind(const std::string& name) const override { return kinds_.idOf(name).has_value(); }
  bool isConstantKind(const std::string& kind) const override {
    const auto k = kinds_.idOf(kind);
    return k && kinds_.has(*k, "lifecycle");
  }
  bool isNamespaceKind(const std::string& kind) const override { return kind == "shop:aisle"; }
  bool isRelation(const std::string& name) const override { return name == "holds"; }
  bool joins(const std::string& relation, const std::string& kind, bool from) const override {
    const auto k = kinds_.idOf(kind);
    if (relation != "holds" || !k) return true;  // the domain says nothing
    return from ? kind == "shop:aisle" : kinds_.isA(*k, *kinds_.idOf("static"));
  }
  const std::vector<std::string>& fields() const override { return fields_; }
  bool declares(const std::string& field) const override {
    return std::find(fields_.begin(), fields_.end(), field) != fields_.end() || field.rfind("tag.", 0) == 0;
  }
  bool isList(const std::string& field) const override { return field == "aisles"; }
  /// A policy is written by its identity, POL- and digits: POL-7.
  bool identityShaped(const std::string& written) const override {
    return written.size() > 4 && written.rfind("POL-", 0) == 0 &&
           std::all_of(written.begin() + 4, written.end(), [](char c) { return c >= '0' && c <= '9'; });
  }
  const std::vector<std::string>* values(const std::string& field) const override {
    return field == "currency" ? &currencies_ : nullptr;
  }
  const std::string& severityField() const override { return severityField_; }
  const std::string& warningValue() const override { return warningValue_; }
  bool intoUnread(const std::string& name) const override { return name.rfind("vendor::", 0) == 0; }

  const kind::KindTable& kinds() const { return kinds_; }

 private:
  kind::KindTable kinds_;
  std::vector<std::string> fields_{"price", "currency", "level", "aisles", "status", "revision", "text"};  ///< and the family tag.*
  std::vector<std::string> currencies_{"EUR", "USD"};
  std::string severityField_{"level"};
  std::string warningValue_{"advisory"};
};

/// The shop's names: a written name resolves in a scope to the identity the map gives, else "".
class ShopNames : public rules::INames {
 public:
  std::map<std::pair<std::string, std::string>, std::string> resolved;  ///< (name, scope) -> identity
  std::string resolve(const std::string& name, const std::string& scope) const override {
    const auto it = resolved.find({name, scope});
    return it == resolved.end() ? "" : it->second;
  }
};

/// Where the shop read each entity, absolute and with its end, as the shop's own model keeps it.
class ShopPlaces : public rules::IPlaces {
 public:
  std::map<std::string, finding::Location> read;
  finding::Location of(const std::string& id) const override {
    const auto it = read.find(id);
    return it == read.end() ? finding::Location{} : it->second;
  }
};

/// What the shop is handed back, kept as it comes; a formula restated is also kept in the shop's own formulas, when it
/// says where they are, as the shop keeps them in its model.
class ShopOutput : public rules::IOutput {
 public:
  std::vector<std::pair<std::string, rules::Breach>> breaches;
  std::vector<std::pair<std::string, rules::Tabulated>> tables;
  std::vector<std::pair<std::string, std::string>> spoken;
  std::vector<std::pair<std::string, rules::Formula>> restated;
  std::map<std::string, rules::Formula>* formulas = nullptr;  ///< the shop's own formulas, written over when restated
  void breach(const std::string& rule, rules::Breach breach) override { breaches.emplace_back(rule, std::move(breach)); }
  void tabulate(const std::string& table, rules::Tabulated tabulated) override {
    tables.emplace_back(table, std::move(tabulated));
  }
  void speak(const std::string& rule, const std::string& entity) override { spoken.emplace_back(rule, entity); }
  void restate(const std::string& id, const rules::Formula& formula) override {
    restated.emplace_back(id, formula);
    if (formulas) (*formulas)[id] = formula;
  }
  /// Whether a rule holds, as the shop keeps it: nothing breaks it.
  bool holds(const std::string& rule) const {
    return std::none_of(breaches.begin(), breaches.end(), [&rule](const auto& b) { return b.first == rule; });
  }
};

/// The shop's severities and its catalogue: codes are data (CodeId), printed SHOP-*, one per place that tells a finding,
/// in RuleCode's order; BrokenWarning's is a warning, the rest errors.
inline finding::SeverityTable shopSeverities() {
  return finding::SeverityTable({{"error", true, false, "error"}, {"warning", false, false, "warning"}});
}

inline std::vector<finding::CodeRow<finding::CodeId>> shopCodes() {
  const std::array<const char*, rules::kRuleCodes> printed{
      "SHOP-UNKNOWN", "SHOP-ARITY", "SHOP-UNSAFE", "SHOP-UNSTRATIFIED", "SHOP-PATTERN",
      "SHOP-RESERVED", "SHOP-BROKEN", "SHOP-ADVISORY-BROKEN", "SHOP-NEVER-JOINS"};
  std::vector<finding::CodeRow<finding::CodeId>> rows;
  for (std::size_t i = 0; i < printed.size(); ++i) {
    const bool warning = i == static_cast<std::size_t>(rules::RuleCode::BrokenWarning) ||
                         i == static_cast<std::size_t>(rules::RuleCode::NeverMatches);
    rows.push_back({finding::CodeId(i), printed[i], finding::SeverityId(warning ? 1 : 0), "", ""});
  }
  return rows;
}

/// The shop's checks: each place tells the code at its own place in the shop's catalogue.
inline rules::Checks<finding::CodeId> shopChecks(const finding::Catalogue<finding::CodeId>& catalogue) {
  std::array<finding::CodeId, rules::kRuleCodes> codes{
      finding::CodeId(0), finding::CodeId(1), finding::CodeId(2), finding::CodeId(3), finding::CodeId(4),
      finding::CodeId(5), finding::CodeId(6), finding::CodeId(7), finding::CodeId(8)};
  return rules::Checks<finding::CodeId>(catalogue, codes);
}

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_RULES_SHOPTOOL_HPP
