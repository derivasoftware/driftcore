#include "drift/core/scene/Vocabulary.hpp"

#include <stdexcept>
#include <string>

namespace drift {
namespace core {
namespace scene {


Vocabulary::Vocabulary(const SceneDocument& document) {
  for (const SceneKind& k : document.kinds) {
    const auto made = kinds_.find(k.name);
    if (made != kinds_.end()) {
      const SceneKind& was = made->second;
      if (was.role != k.role || was.category != k.category || was.notation != k.notation)
        throw std::invalid_argument("scene kind '" + k.name + "' is declared two ways");
      continue;
    }
    if (!k.notation.empty()) check(k.notation);
    kinds_.emplace(k.name, k);
  }
  for (const SceneTag& t : document.tags) {
    const auto made = tags_.find(t.name);
    if (made != tags_.end()) {
      if (made->second.shown != t.shown) throw std::invalid_argument("scene tag '" + t.name + "' is declared two ways");
      continue;
    }
    tags_.emplace(t.name, t);
  }
  for (const Node& n : document.nodes)
    for (const Tag& t : n.tags)
      if (!tags_.count(t.name)) throw std::invalid_argument("tag '" + t.name + "' of node '" + n.id + "' is not declared");
}

Role Vocabulary::role(const Node& node) const {
  if (node.role) return *node.role;
  const auto kind = kinds_.find(node.stereotype);
  if (kind != kinds_.end()) return kind->second.role;
  if (node.kind == "package" || node.kind == "module") return Role::Container;
  if (node.kind == "interface") return Role::Contract;
  if (node.kind == "row") return Role::Member;
  return Role::Type;
}

std::string Vocabulary::role(const Link& link) {
  if (link.kind == "inherits") return "hierarchy";
  if (link.kind == "realises") return "contract";
  if (link.kind == "owns") return "ownership";
  if (link.kind == "shares" || link.kind == "refs" || link.kind == "uses" || link.kind == "calls") return "use";
  return "";
}

std::string Vocabulary::label(const Node& node) const {
  if (!node.member) return node.label;
  const auto kind = kinds_.find(node.stereotype);
  const bool own = kind != kinds_.end() && !kind->second.notation.empty();
  std::string out = compose(own ? kind->second.notation : coreNotation(), node);
  for (const Tag& t : node.tags) {
    const auto tag = tags_.find(t.name);
    if (tag != tags_.end() && tag->second.shown) out += "  «" + t.name + (t.value.empty() ? "" : " " + t.value) + "»";
  }
  return out;
}

std::string Vocabulary::word(Role role) {
  switch (role) {
    case Role::Container:
      return "container";
    case Role::Contract:
      return "contract";
    case Role::Type:
      return "type";
    case Role::Value:
      return "value";
    case Role::Function:
      return "function";
    case Role::Member:
      return "member";
  }
  return "";
}

Role Vocabulary::named(const std::string& word) {
  for (const Role r : {Role::Container, Role::Contract, Role::Type, Role::Value, Role::Function, Role::Member})
    if (Vocabulary::word(r) == word) return r;
  throw std::invalid_argument("'" + word + "' is no role of the core");
}

const std::string& Vocabulary::coreNotation() {
  static const std::string notation = "{vis }{name}{(params)}{: type}{ [mult]}{ = default}{  detail}";
  return notation;
}

void Vocabulary::check(const std::string& notation) {
  std::size_t at = 0;
  while (at < notation.size()) {
    const std::size_t open = notation.find_first_of("{}", at);
    if (open == std::string::npos) return;
    const std::size_t close = notation.find_first_of("{}", open + 1);
    if (notation[open] == '}' || close == std::string::npos || notation[close] == '{')
      throw std::invalid_argument("notation '" + notation + "' has a brace that closes no group");
    std::string before, part, after;
    if (!split(notation.substr(open + 1, close - open - 1), before, part, after) || !known(part))
      throw std::invalid_argument("notation '" + notation + "' names no part the core knows in {" +
                                  notation.substr(open + 1, close - open - 1) + "}");
    at = close + 1;
  }
}

bool Vocabulary::split(const std::string& text, std::string& out_before, std::string& out_part, std::string& out_after) {
  const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
  std::size_t start = std::string::npos, end = std::string::npos;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (!letter(text[i])) continue;
    if (start != std::string::npos && i != end) return false;  // a second run of letters
    if (start == std::string::npos) start = i;
    end = i + 1;
  }
  if (start == std::string::npos) return false;
  out_before = text.substr(0, start);
  out_part = text.substr(start, end - start);
  out_after = text.substr(end);
  return true;
}

bool Vocabulary::known(const std::string& part) {
  return part == "vis" || part == "name" || part == "params" || part == "type" || part == "mult" || part == "default" ||
         part == "detail";
}

bool Vocabulary::value(const std::string& part, const Node& node, std::string& out_said) {
  const Member& m = *node.member;
  if (part == "params") {  // there when it is given, even empty
    if (!m.params) return false;
    out_said.clear();
    for (std::size_t i = 0; i < m.params->size(); ++i) out_said += (i ? ", " : "") + (*m.params)[i];
    return true;
  }
  out_said = part == "vis"       ? node.visibility
        : part == "name"    ? m.name
        : part == "type"    ? m.type
        : part == "mult"    ? m.multiplicity
        : part == "default" ? m.defaultValue
                            : m.detail;
  return !out_said.empty();
}

std::string Vocabulary::compose(const std::string& notation, const Node& node) {
  std::string out;
  std::size_t at = 0;
  while (at < notation.size()) {
    const std::size_t open = notation.find('{', at);
    if (open == std::string::npos) {
      out += notation.substr(at);
      break;
    }
    out += notation.substr(at, open - at);
    const std::size_t close = notation.find('}', open);
    std::string before, part, after, said;
    split(notation.substr(open + 1, close - open - 1), before, part, after);
    if (value(part, node, said)) out += before + said + after;
    at = close + 1;
  }
  return out;
}

}  // namespace scene
}  // namespace core
}  // namespace drift
