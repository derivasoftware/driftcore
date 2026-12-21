#include "drift/core/scene/StyleSheet.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

namespace drift {
namespace core {
namespace scene {

// what each property takes (DS-1336): colour, flag, word, dash, number, or one of the words after the colon, by |; a
// node's form, corners and badge, a relation's badge and its draw as a badge (DS-1338, REQ-01756-1); a node's highlight
// and its note, a short text, mostly the agent's (DS-1339, REQ-01757-1)
const std::map<std::string, std::string>& StyleSheet::takes(bool link) {
  static const std::map<std::string, std::string> node = {
      {"accent", "colour"}, {"letter", "word"},  {"chip", "word"},  {"fill", "colour"}, {"stroke", "colour"},
      {"text", "colour"},   {"italic", "flag"},  {"bold", "flag"},  {"dim", "flag"},    {"dash", "dash"},
      {"hidden", "flag"},   {"layout", "one of:grid|list|collapsed|rows|table"},
      {"draw", "one of:frame|box|port"},  {"shape", "one of:round|square|pill"},  {"badge", "one of:letter|none"},
      {"highlight", "colour"},            {"note", "text"}};
  static const std::map<std::string, std::string> relation = {
      {"draw", "one of:arrow|touch|hidden|badge"},
      {"badge", "word"},
      {"color", "colour"},
      {"dash", "dash"},
      {"width", "number"},
      {"head", "one of:open|arrow|triangle|diamond|hollow|none"},
      {"tail", "one of:open|arrow|triangle|diamond|hollow|none"}};
  return link ? relation : node;
}

// the keys a selector is written with: a node's, or a relation's after link
const std::set<std::string>& StyleSheet::keys(bool link) {
  // artefact: an artefact class of the traces panel, the core's word for it (DS-1355, REQ-01759-1)
  static const std::set<std::string> node = {"role", "node", "kind", "tag", "visibility", "in", "id", "artefact"};
  static const std::set<std::string> relation = {"kind", "role", "from", "to"};
  return link ? relation : node;
}

// digits with at most one point
bool StyleSheet::number(const std::string& v) {
  if (v.empty() || v == ".") return false;
  bool dot = false;
  for (char c : v) {
    if (c == '.' && !dot) {
      dot = true;
      continue;
    }
    if (c < '0' || c > '9') return false;
  }
  return true;
}

StyleSheet::StyleSheet(const std::vector<StyleSource>& sources) {
  for (std::size_t i = 0; i < sources.size(); ++i) read(sources[i], static_cast<int>(i));
}

StyleSheet::StyleSheet(const std::vector<StyleSource>& sources, const std::set<std::string>& declared) : declared_(&declared) {
  for (std::size_t i = 0; i < sources.size(); ++i) read(sources[i], static_cast<int>(i));
  declared_ = nullptr;  // read: the words are the caller's, not kept
}

const std::vector<StyleRule>& StyleSheet::rules() const { return rules_; }

const std::vector<StyleProblem>& StyleSheet::problems() const { return problems_; }

int StyleSheet::weight(const std::string& key) {
  if (key == "role" || key == "node" || key == "artefact") return 1;
  if (key == "kind" || key == "tag" || key == "visibility") return 2;
  if (key == "in" || key == "from" || key == "to") return 3;
  if (key == "id") return 5;
  return 0;
}

std::string StyleSheet::word(StyleLayer layer) {
  switch (layer) {
    case StyleLayer::Core:
      return "core";
    case StyleLayer::Tool:
      return "tool";
    case StyleLayer::Design:
      return "design";
    case StyleLayer::Agent:
      return "agent";
    case StyleLayer::Reader:
      return "reader";
  }
  return "design";
}

const std::set<std::string>& StyleSheet::coreWords() {
  static const std::set<std::string> words = {
      "container", "contract", "type", "value", "function", "member",                                          // roles
      "package", "module", "interface", "unit", "row",                                                          // node kinds
      "inherits", "realises", "owns", "shares", "refs", "uses", "calls", "consumes", "depends", "breaks",      // relation kinds
      "hierarchy", "ownership", "use",                                                                          // their roles
      "constraint", "requirement", "usecase", "verification"};                                                  // artefact classes
  return words;
}

bool StyleSheet::named(const std::string& word, StyleLayer& out_layer) {
  for (StyleLayer l : {StyleLayer::Core, StyleLayer::Tool, StyleLayer::Design, StyleLayer::Agent, StyleLayer::Reader})
    if (StyleSheet::word(l) == word) {
      out_layer = l;
      return true;
    }
  return false;
}

std::string StyleSheet::trim(const std::string& text) {
  const auto b = text.find_first_not_of(" \t\r");
  if (b == std::string::npos) return "";
  const auto e = text.find_last_not_of(" \t\r");
  return text.substr(b, e - b + 1);
}

std::string StyleSheet::unquote(const std::string& text) {
  if (text.size() >= 2 && text.front() == '"' && text.back() == '"') return text.substr(1, text.size() - 2);
  return text;
}

// the text split at each `at` outside quotes
std::vector<std::string> StyleSheet::split(const std::string& text, char at) {
  std::vector<std::string> out(1);
  bool quoted = false;
  for (char c : text) {
    if (c == '"') quoted = !quoted;
    if (c == at && !quoted) {
      out.emplace_back();
      continue;
    }
    out.back() += c;
  }
  return out;
}

// the words of a selector, a quoted one kept whole without its quotes
std::vector<std::string> StyleSheet::words(const std::string& text) {
  std::vector<std::string> out;
  std::string w;
  bool quoted = false, any = false;
  for (char c : text) {
    if (c == '"') {
      quoted = !quoted;
      any = true;
      continue;
    }
    if (!quoted && (c == ' ' || c == '\t')) {
      if (any) out.push_back(w);
      w.clear();
      any = false;
      continue;
    }
    w += c;
    any = true;
  }
  if (any) out.push_back(w);
  return out;
}

bool StyleSheet::colour(const std::string& v) {
  if (v.size() == 7) {  // #rrggbb, and no #rgb (DS-1354)
    if (v[0] == '#') {
      for (std::size_t i = 1; i < v.size(); ++i)
        if (!std::isxdigit(static_cast<unsigned char>(v[i]))) return false;
      return true;
    }
  }
  return tokens().count(v) > 0;  // a token of the viewer's palette, as its CSS variable names it (DS-1354)
}

const std::set<std::string>& StyleSheet::tokens() {
  static const std::set<std::string> all = {
      "bg",       "panel",      "fg",           "muted",         "line",         "soft",        "accent",
      "accent-soft", "req",     "req-soft",     "priv",          "pkg",          "mod",         "ifc",
      "hue-1",    "hue-2",      "hue-3",        "hue-4",         "hue-5",        "hue-6",       "hue-7",
      "hue-8",    "role-type",  "role-contract", "role-value",   "role-function", "ok",         "warn",
      "bad",      "r-owns",     "r-agg",        "r-uses",        "r-calls",      "light-owns",  "light-refs",
      "light-shares", "light-uses", "light-consumes", "light-calls", "rule",     "r-inherits",  "r-has",
      "r-refers", "v-pub",      "v-prot",       "v-priv",        "s-ty",         "s-pn",        "you",
      "shadow",   "shadow-pop", "shadow-soft"};
  return all;
}

void StyleSheet::read(const StyleSource& source, int index) {
  std::string pending;
  int startedAt = 0, line = source.line;
  std::size_t at = 0;
  while (at <= source.text.size()) {
    const std::size_t end = source.text.find('\n', at);
    std::string raw = source.text.substr(at, end == std::string::npos ? std::string::npos : end - at);
    // a comment runs from // outside quotes to the end of the line
    bool quoted = false;
    for (std::size_t i = 0; i + 1 < raw.size(); ++i) {
      if (raw[i] == '"') quoted = !quoted;
      if (!quoted && raw[i] == '/' && raw[i + 1] == '/') {
        raw.resize(i);
        break;
      }
    }
    const std::string text = trim(raw);
    if (!text.empty()) {
      if (pending.empty()) startedAt = line;
      pending += (pending.empty() ? "" : " ") + text;
      if (pending.back() != ',') {
        rule(source, index, startedAt, pending);
        pending.clear();
      }
    }
    if (end == std::string::npos) break;
    at = end + 1;
    ++line;
  }
  if (!pending.empty()) rule(source, index, startedAt, pending);
}

void StyleSheet::rule(const StyleSource& source, int index, int line, const std::string& text) {
  const auto fail = [&](const std::string& why) { problems_.push_back({source.file, line, why}); };
  // the selector ends at the first colon followed by a space or the end, outside quotes
  std::size_t colon = std::string::npos;
  bool quoted = false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '"') quoted = !quoted;
    if (!quoted && text[i] == ':' && (i + 1 == text.size() || text[i + 1] == ' ' || text[i + 1] == '\t')) {
      colon = i;
      break;
    }
  }
  if (colon == std::string::npos) {
    fail("the rule \"" + text + "\" has no ':' after its selector");
    return;
  }
  StyleRule r;
  r.layer = source.layer;
  r.source = index;
  r.file = source.file;
  r.line = line;
  r.selector = trim(text.substr(0, colon));
  std::string why;
  if (!selector(r.selector, r, why)) {
    fail(why);
    return;
  }
  if (declared_ && source.layer == StyleLayer::Tool)  // a tool's layer names its own words and the core's (DS-1337)
    for (const StyleClause& c : r.clauses) {
      if (c.key != "kind" && c.key != "tag" && c.key != "role" && c.key != "node") continue;
      for (const std::string& v : c.values) {
        const std::string w = c.key == "tag" ? v.substr(0, v.find('=')) : v;
        if (!declared_->count(w) && !coreWords().count(w)) {
          fail("the tool's layer names '" + w + "', a word its tool does not declare");
          return;
        }
      }
    }
  std::string props = trim(text.substr(colon + 1));
  if (!props.empty() && props.back() == ',') props.pop_back();
  for (const std::string& part : split(props, ',')) {
    const std::string p = trim(part);
    if (p.empty()) continue;
    const auto space = p.find_first_of(" \t");
    const std::string name = p.substr(0, space);
    const std::string value = space == std::string::npos ? "yes" : unquote(trim(p.substr(space)));
    if (!property(r.link, name, value, why)) {
      fail(why);
      return;
    }
    r.properties.emplace_back(name, value);
  }
  if (r.properties.empty()) {
    fail("the rule \"" + r.selector + "\" sets no property");
    return;
  }
  rules_.push_back(std::move(r));
}

bool StyleSheet::selector(const std::string& text, StyleRule& out_rule, std::string& out_why) const {
  std::vector<std::string> w = words(text);
  if (!w.empty() && w[0] == "link") {
    out_rule.link = true;
    w.erase(w.begin());
  }
  if (w.empty() || (w.size() == 1 && w[0] == "*")) return true;
  if (out_rule.link && w.size() == 1) w.insert(w.begin(), "kind");  // link owns: a relation's kind
  if (w.size() % 2) {
    out_why = "the selector \"" + text + "\" needs pairs of key and value";
    return false;
  }
  static const std::set<std::string> nodeRoles = {"container", "contract", "type", "value", "function", "member"};
  static const std::set<std::string> linkRoles = {"hierarchy", "contract", "ownership", "use"};
  static const std::set<std::string> nodeKinds = {"package", "module", "interface", "unit", "row"};
  for (std::size_t i = 0; i < w.size(); i += 2) {
    const std::string& key = w[i];
    if (!keys(out_rule.link).count(key)) {
      out_why = "the selector \"" + text + "\" has no key '" + key + "' for " + (out_rule.link ? "a relation" : "a node");
      return false;
    }
    StyleClause c{key, split(w[i + 1], '|')};
    for (const std::string& v : c.values) {
      const bool bad = v.empty() || (key == "role" && !(out_rule.link ? linkRoles : nodeRoles).count(v)) ||
                       (key == "node" && !nodeKinds.count(v));
      if (bad) {
        out_why = "the selector \"" + text + "\" gives '" + key + "' the value '" + v + "', which it does not take";
        return false;
      }
    }
    out_rule.specificity += weight(key);
    out_rule.clauses.push_back(std::move(c));
  }
  return true;
}

bool StyleSheet::property(bool link, const std::string& name, const std::string& value, std::string& out_why) {
  const auto& known = takes(link);
  const auto p = known.find(name);
  if (p == known.end()) {
    out_why = "there is no property '" + name + "' for " + std::string(link ? "a relation" : "a node");
    return false;
  }
  const std::string& kind = p->second;
  bool ok = true;
  if (kind == "colour") {
    ok = colour(value);
  } else if (kind == "flag") {
    ok = value == "yes" || value == "no";
  } else if (kind == "number") {
    ok = number(value);
  } else if (kind == "text") {
    ok = !value.empty() && value.find('\n') == std::string::npos;
  } else if (kind == "word") {
    ok = !value.empty() && value.find_first_of(" \t") == std::string::npos;
  } else if (kind == "dash") {
    ok = value == "none";
    if (!ok) {
      const std::vector<std::string> parts = words(value);
      ok = !parts.empty();
      for (const std::string& d : parts) ok = ok && number(d);
    }
  } else {  // one of:a|b|c
    const std::vector<std::string> list = split(kind.substr(kind.find(':') + 1), '|');
    ok = std::find(list.begin(), list.end(), value) != list.end();
  }
  if (!ok) out_why = "the property '" + name + "' does not take '" + value + "'";
  if (!ok && kind == "colour")  // DS-1354
    out_why += !value.empty() && value[0] == '#' ? ": a colour is written #rrggbb" : ": it is no token of the viewer's palette";
  return ok;
}

}  // namespace scene
}  // namespace core
}  // namespace drift
