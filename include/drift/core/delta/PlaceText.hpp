#ifndef DRIFTCORE_DELTA_PLACETEXT_HPP
#define DRIFTCORE_DELTA_PLACETEXT_HPP

#include <cstdint>
#include <string>
#include <string_view>

#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace delta {

/// How a timeline holds a place among its names (DS-1066): a text in the core's place format, file:line:column as a
/// finding::Location is written, is held as its path, interned once, and its "line:column", so a place that shifts
/// below an edit adds a short text and not its path again. Any other text is held as it is. Joined back, the text is
/// byte for byte what was given. Only texts the caller marks as places are split: a cosmetic field's value and a
/// finding's place.
class PlaceText {
 public:
  /// The id a text is held under in out_names.
  static std::uint32_t intern(drift::core::memory::Strings& out_names, std::string_view text, bool place);
  /// The text an id holds, joined back; out_buffer holds it when it had to be joined or unescaped.
  static std::string_view text(const drift::core::memory::Strings& names, std::uint32_t id, std::string& out_buffer);
  /// The file a text in the place format names, its path; any other text whole (DS-1157: a place that only shifts
  /// line or column is where it was).
  static std::string_view file(std::string_view text);
  /// Whether two ids held in `names` name the same file: two places by their paths, anything else by its text.
  static bool sameFile(const drift::core::memory::Strings& names, std::uint32_t a, std::uint32_t b);

 private:
  /// Whether the text is file:line:column with a path and two runs of digits; its path and "line:column".
  static bool split(std::string_view text, std::string_view& out_path, std::string_view& out_rest);
  static bool digits(std::string_view text);

  static constexpr char kEscaped = '\x01';  // a text that began with a mark, held after one more
  static constexpr char kPlace = '\x02';    // the path's id, 4 bytes little-endian, then "line:column"
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_PLACETEXT_HPP
