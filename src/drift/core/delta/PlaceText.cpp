#include "drift/core/delta/PlaceText.hpp"

namespace drift {
namespace core {
namespace delta {

std::uint32_t PlaceText::intern(drift::core::memory::Strings& out_names, std::string_view text, bool place) {
  if (!text.empty() && (text[0] == kEscaped || text[0] == kPlace)) return out_names.intern(std::string(1, kEscaped) + std::string(text));
  std::string_view path, rest;
  if (!place || !split(text, path, rest)) return out_names.intern(text);
  const std::uint32_t pathId = out_names.intern(path);
  std::string held(1, kPlace);
  for (int shift = 0; shift < 32; shift += 8) held += static_cast<char>((pathId >> shift) & 0xFF);
  held += rest;
  return out_names.intern(held);
}

std::string_view PlaceText::text(const drift::core::memory::Strings& names, std::uint32_t id, std::string& out_buffer) {
  const std::string_view held = names.view(id);
  if (held.empty() || (held[0] != kEscaped && held[0] != kPlace)) return held;
  if (held[0] == kEscaped) return held.substr(1);
  std::uint32_t pathId = 0;
  for (int i = 0; i < 4; ++i) pathId |= static_cast<std::uint32_t>(static_cast<unsigned char>(held[1 + i])) << (8 * i);
  out_buffer.assign(names.view(pathId));
  out_buffer += ':';
  out_buffer.append(held.substr(5));
  return out_buffer;
}

std::string_view PlaceText::file(std::string_view text) {
  std::string_view path, rest;
  return split(text, path, rest) ? path : text;
}

bool PlaceText::sameFile(const drift::core::memory::Strings& names, std::uint32_t a, std::uint32_t b) {
  if (a == b) return true;
  const std::string_view x = names.view(a), y = names.view(b);
  if (x.size() < 5 || y.size() < 5 || x[0] != kPlace || y[0] != kPlace) return false;
  return x.substr(1, 4) == y.substr(1, 4);  // the path's id, held in the same names
}

bool PlaceText::split(std::string_view text, std::string_view& out_path, std::string_view& out_rest) {
  const std::size_t second = text.rfind(':');
  if (second == std::string_view::npos || second == 0) return false;
  const std::size_t first = text.rfind(':', second - 1);
  if (first == std::string_view::npos || first == 0) return false;
  if (!digits(text.substr(first + 1, second - first - 1)) || !digits(text.substr(second + 1))) return false;
  out_path = text.substr(0, first);
  out_rest = text.substr(first + 1);
  return true;
}

bool PlaceText::digits(std::string_view text) {
  if (text.empty()) return false;
  for (const char c : text)
    if (c < '0' || c > '9') return false;
  return true;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
