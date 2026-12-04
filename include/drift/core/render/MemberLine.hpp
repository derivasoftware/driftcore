#ifndef DRIFT_CORE_RENDER_MEMBERLINE_HPP
#define DRIFT_CORE_RENDER_MEMBERLINE_HPP

#include <cstddef>
#include <string>

namespace drift {
namespace core {
namespace render {

/// A member's line as its parts, read by hand in one pass: no stack that grows with the line (DS-817).
/// `+ abstract run(model: Model) -> list<Finding>`, `- items: list<T> = 0`, or any other text.
struct MemberLine {
  enum class Form { Other, Method, Attribute };
  bool read = false;         ///< false for a line whose text goes on after its first line: drawn whole, as it is
  char visibility = 0;       ///< + - # ~, or 0 for none
  std::string modifiers;     ///< abstract, static and const, as written
  std::string body;          ///< what follows them, without the spaces around it
  Form form = Form::Other;
  std::string name;          ///< a method's or an attribute's
  std::string parameters;    ///< a method's, as written between its parentheses
  bool typed = false;        ///< the method says what it returns
  std::string type;          ///< what a method returns, or an attribute's type
  bool defaulted = false;    ///< the attribute has a default
  std::string defaultValue;
  static MemberLine of(const std::string& line);

 private:
  static bool blank(char c);
  static std::size_t pastBlanks(const std::string& text, std::size_t at);
  /// The text from `at` to the end without the blanks before it; of blanks alone, the last one; false when there is none.
  static bool restOf(const std::string& text, std::size_t at, std::string& out);
  void readMethod();
  void readAttribute();
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_RENDER_MEMBERLINE_HPP
