#ifndef DRIFTCORE_RULES_FACTSSURFACE_HPP
#define DRIFTCORE_RULES_FACTSSURFACE_HPP

#include <cstddef>
#include <cstdint>
#include <regex>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "drift/core/rules/Extension.hpp"

namespace drift {
namespace core {
namespace rules {

/// What the search (Solver, Strata through it) reads of the facts it solves over: the read surface ds's Facts has
/// today, less the formulas (DS-1201: agreed by T2 and T3, the facts' two sides). Solver<F> and Strata<F> are
/// templated on a type F that has every member below, with these exact meanings; no virtual call, so a solve costs
/// what it costs on ds's Facts today.
///
/// Names. A name is a `const std::string*` the facts keep (dense ids behind it, DS-765); two names are compared with
/// same(), never by pointer alone.
///
///   const std::string* placeOf(const std::string* name) const;      where the facts keep a text; nullptr if not kept
///   bool same(const std::string* a, const std::string* b) const;     by place when both are kept, else by text
///
/// Kinds. By the name a rule writes. With a KindTable (T3), a kind answers by descent: a base's members are its
/// descendants', as ONE list merged in name order, not the kinds' lists one after another (that is eachRanged's
/// multi-kind order, DS-1143, which stays the evaluator's). Flat kinds give the answers ds's facts give now.
///
///   int kindIndex(const std::string& kind) const;          -1 only when no entity is of the kind nor of any kind under
///                                                          it: a base with no entity of its own still gets an index
///   const std::vector<const std::string*>& members(int kind) const;               in name order; none for -1
///   const std::vector<const std::string*>& ofKind(const std::string& kind) const; members(kindIndex(kind))
///   bool isOfKind(const std::string* id, int kind) const;                         declared and of it (a bit);
///                                                          declared = not expected, which T3 reads through the
///                                                          tool's FactWords (@expected)
///   bool isOfKind(const std::string& id, const std::string& kind) const;
///
/// Relations. By the name the tool lends; Visit is bool(const std::string*) or bool(const std::string*, const
/// std::string*), and returning false stops the walk; each returns whether it never stopped.
///
///   int relationIndex(const std::string& relation) const;                         -1 when the model has none
///   std::size_t pairs(int relation) const;                                        0 for -1
///   template <class Visit> bool eachTarget(int relation, const std::string* from, Visit&&) const;  in stated order
///   template <class Visit> bool eachSource(int relation, const std::string* to, Visit&&) const;
///   template <class Visit> bool eachPair(int relation, Visit&&) const;            sources in name order
///
/// Containment (contains, DS-268).
///
///   const std::string* parentOf(const std::string* id) const;                     nullptr at the top
///   template <class Visit> bool eachChild(const std::string* id, Visit&&) const;
///   std::uint32_t heldCount(const std::string* id) const;                         an estimate, for the solver only
///
/// Values. No tool word inside: fields, properties and flags are read as values the entity carries under
/// the names the rule writes; T3 reads them from FactBase values (@flags, a call's args/params fields).
///
///   std::string fieldOf(const std::string& id, const std::string& field) const;        "" when none
///   std::string propertyOf(const std::string& id, const std::string& property) const;  name, id or kind; "" if none
///   bool flagged(const std::string& id, const std::string& flag) const;
///   std::vector<std::pair<std::string, std::string>> argsTo(const std::string& call) const;  parameter, argument
///
/// What the evaluator resolved and derived before a solve (written between solves only, DS-381).
///
///   const std::string* constantOf(const std::string& owner, const std::string& written) const;  nullptr if unresolved
///   const std::regex* patternOf(const std::string& owner, const std::string& written) const;    nullptr if uncompiled
///   const Extension* derived(const std::string& definition) const;                              nullptr if nothing yet
///   void reading() const;  void done() const;                                    a solve starts and ends reading
///
/// Not this surface: the evaluator's reads (ofKindIn, eachRanged, contains, record, learn, derive/deriveRows, holds,
/// locationOf, scopeOf, declared, written*) are T4's surface. T3's Facts implements both.
///
/// Off the surface: formulas() and kindIs(). Strata takes the formula map (T1's Formula) itself, and tells
/// a definition by Formula::of (T1, set by the tool's binder), not by ds's Kind::Definition. definitionOf() stays a
/// free function below, since it is only constantOf() under the "call:" key the evaluator records.
///
/// C++17 has no concept keyword, so the surface is this list and assertFactsSurface<F>(), which the search asserts and
/// each facts type's test instantiates.

/// The definition a formula applies by the name it writes; "" when it names none.
template <class F>
std::string definitionOf(const F& facts, const std::string& owner, const std::string& name) {
  const std::string* d = facts.constantOf(owner, "call:" + name);
  return d ? *d : std::string();
}

/// Whether `probe`, a generic lambda whose declared return type reads one member, can be called on an F: false when F
/// lacks the member or it has another signature, never a compile error.
template <class F, class Probe>
constexpr bool can(Probe) {
  return std::is_invocable<Probe, const F&>::value;
}

/// The types assertFactsSurface's probes name, each by this namespace: MSVC finds neither a local alias of a function
/// template nor what a using-directive in it brings in a generic lambda's return type, and the probe says false
/// (DS-1369).
namespace surface {
using Name = const std::string*;
using List = const std::vector<Name>&;
using Visit1 = bool (*)(Name);
using Visit2 = bool (*)(Name, Name);
using Text = std::string;  // a text argument, by type only: nothing is called
}  // namespace surface

/// Fails to compile when F is not facts the search can read, naming the first member it lacks; true otherwise. The
/// member lists must come by reference: a copy would be made in the search's innermost loop.
template <class F>
constexpr bool assertFactsSurface() {
  static_assert(
      can<F>([](const auto& f)
                 -> std::enable_if_t<std::is_same<decltype(f.placeOf(surface::Name{})), surface::Name>::value> {}),
      "facts surface: placeOf(const std::string*) -> const std::string*");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.same(surface::Name{}, surface::Name{})), void()) {}),
                "facts surface: same");
  static_assert(can<F>([](const auto& f) -> decltype(int(f.kindIndex(surface::Text())), void()) {}),
                "facts surface: kindIndex");
  static_assert(
      can<F>([](const auto& f) -> std::enable_if_t<std::is_same<decltype(f.members(0)), surface::List>::value> {}),
      "facts surface: members(int) -> const std::vector<const std::string*>&");
  static_assert(
      can<F>([](const auto& f)
                 -> std::enable_if_t<std::is_same<decltype(f.ofKind(surface::Text())), surface::List>::value> {}),
      "facts surface: ofKind(const std::string&) -> const std::vector<const std::string*>&");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.isOfKind(surface::Name{}, 0)), void()) {}),
                "facts surface: isOfKind(const std::string*, int)");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.isOfKind(surface::Text(), surface::Text())), void()) {}),
                "facts surface: isOfKind(const std::string&, const std::string&)");
  static_assert(can<F>([](const auto& f) -> decltype(int(f.relationIndex(surface::Text())), void()) {}),
                "facts surface: relationIndex");
  static_assert(can<F>([](const auto& f) -> decltype(std::size_t(f.pairs(0)), void()) {}), "facts surface: pairs");
  static_assert(
      can<F>([](const auto& f) -> decltype(bool(f.eachTarget(0, surface::Name{}, surface::Visit1{})), void()) {}),
      "facts surface: eachTarget");
  static_assert(
      can<F>([](const auto& f) -> decltype(bool(f.eachSource(0, surface::Name{}, surface::Visit1{})), void()) {}),
      "facts surface: eachSource");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.eachPair(0, surface::Visit2{})), void()) {}),
                "facts surface: eachPair");
  static_assert(
      can<F>([](const auto& f)
                 -> std::enable_if_t<std::is_same<decltype(f.parentOf(surface::Name{})), surface::Name>::value> {}),
      "facts surface: parentOf(const std::string*) -> const std::string*");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.eachChild(surface::Name{}, surface::Visit1{})), void()) {}),
                "facts surface: eachChild");
  static_assert(can<F>([](const auto& f) -> decltype(std::uint32_t(f.heldCount(surface::Name{})), void()) {}),
                "facts surface: heldCount");
  static_assert(
      can<F>([](const auto& f) -> decltype(std::string(f.fieldOf(surface::Text(), surface::Text())), void()) {}),
      "facts surface: fieldOf");
  static_assert(
      can<F>([](const auto& f) -> decltype(std::string(f.propertyOf(surface::Text(), surface::Text())), void()) {}),
      "facts surface: propertyOf");
  static_assert(can<F>([](const auto& f) -> decltype(bool(f.flagged(surface::Text(), surface::Text())), void()) {}),
                "facts surface: flagged");
  static_assert(
      can<F>([](const auto& f) -> decltype(std::vector<std::pair<std::string, std::string>>(f.argsTo(surface::Text())),
                                           void()) {}),
      "facts surface: argsTo");
  static_assert(
      can<F>([](const auto& f)
                 -> std::enable_if_t<
                     std::is_same<decltype(f.constantOf(surface::Text(), surface::Text())), surface::Name>::value> {}),
      "facts surface: constantOf(owner, written) -> const std::string*");
  static_assert(
      can<F>([](const auto& f) -> std::enable_if_t<std::is_same<decltype(f.patternOf(surface::Text(), surface::Text())),
                                                                const std::regex*>::value> {}),
      "facts surface: patternOf(owner, written) -> const std::regex*");
  static_assert(
      can<F>([](const auto& f)
                 -> std::enable_if_t<std::is_same<decltype(f.derived(surface::Text())), const Extension*>::value> {}),
      "facts surface: derived(definition) -> const Extension*");
  static_assert(can<F>([](const auto& f) -> decltype(f.reading(), f.done(), void()) {}),
                "facts surface: reading, done");
  return true;
}

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FACTSSURFACE_HPP
