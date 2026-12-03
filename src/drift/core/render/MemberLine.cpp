#include "drift/core/render/MemberLine.hpp"

#include <cstddef>

#include "drift/core/text/Text.hpp"

namespace drift {
namespace core {
namespace render {

namespace {
bool blank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }

std::size_t pastBlanks(const std::string& text, std::size_t at) {
  while (at < text.size() && blank(text[at])) ++at;
  return at;
}

// the text from `at` to the end without the blanks before it; of blanks alone, the last one; false when there is none
bool restOf(const std::string& text, std::size_t at, std::string& out) {
  if (at >= text.size()) return false;
  const std::size_t start = pastBlanks(text, at);
  out = text.substr(start == text.size() ? start - 1 : start);
  return true;
}
}  // namespace

MemberLine MemberLine::of(const std::string& line) {
  MemberLine out;
  std::size_t at = pastBlanks(line, 0);
  if (at < line.size() && (line[at] == '+' || line[at] == '-' || line[at] == '#' || line[at] == '~')) out.visibility = line[at++];
  at = pastBlanks(line, at);
  const std::size_t first = at;
  for (bool more = true; more;) {
    more = false;
    for (const char* word : {"abstract", "static", "const"}) {
      const std::size_t end = at + std::string(word).size();
      if (line.compare(at, end - at, word) != 0 || end >= line.size() || !blank(line[end])) continue;
      at = pastBlanks(line, end);
      more = true;
      break;
    }
  }
  if (line.find_first_of("\n\r", at) != std::string::npos) return MemberLine();
  out.read = true;
  out.modifiers = line.substr(first, at - first);
  out.body = std::string(text::trimSpaces(std::string_view(line).substr(at)));
  out.readMethod();
  if (out.form == Form::Other) out.readAttribute();
  return out;
}

void MemberLine::readMethod() {
  std::size_t end = 0;
  while (end < body.size() && !blank(body[end]) && body[end] != '(') ++end;
  const std::size_t open = pastBlanks(body, end);
  if (end == 0 || open >= body.size() || body[open] != '(') return;
  // the last ) that nothing follows, or that -> and a type follow
  for (std::size_t close = body.rfind(')'); close != std::string::npos && close > open; close = body.rfind(')', close - 1)) {
    const std::size_t after = pastBlanks(body, close + 1);
    if (after < body.size()) {
      if (body.compare(after, 2, "->") != 0 || !restOf(body, after + 2, type)) continue;
      typed = true;
    }
    form = Form::Method;
    name = body.substr(0, end);
    parameters = body.substr(open + 1, close - open - 1);
    return;
  }
}

void MemberLine::readAttribute() {
  std::size_t end = 0;
  while (end < body.size() && !blank(body[end]) && body[end] != ':') ++end;
  const std::size_t colon = pastBlanks(body, end);
  if (end == 0 || colon >= body.size() || body[colon] != ':') return;
  const std::size_t equals = body.find('=', colon + 1);
  const std::size_t stop = equals == std::string::npos ? body.size() : equals;
  if (stop == colon + 1) return;  // no type
  std::size_t start = pastBlanks(body, colon + 1);
  if (start >= stop) start = stop - 1;  // of blanks alone, the last one
  std::size_t last = stop;
  if (equals != std::string::npos) {
    if (!restOf(body, equals + 1, defaultValue)) return;
    while (last > start + 1 && blank(body[last - 1])) --last;
    defaulted = true;
  }
  form = Form::Attribute;
  name = body.substr(0, end);
  type = body.substr(start, last - start);
}

}  // namespace render
}  // namespace core
}  // namespace drift
