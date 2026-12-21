#ifndef DRIFTCORE_SCENE_STYLESHEET_HPP
#define DRIFTCORE_SCENE_STYLESHEET_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/scene/StyleLayer.hpp"
#include "drift/core/scene/StyleProblem.hpp"
#include "drift/core/scene/StyleRule.hpp"
#include "drift/core/scene/StyleSource.hpp"

namespace drift {
namespace core {
namespace scene {

/// The presentation layer's rules, read once in one language for every layer (DS-1336). A rule is one line,
/// `selector: property value, property value`; a line that ends in a comma goes on in the next and // starts a
/// comment. The selector ends at the first colon followed by a space or by the end of the line, so an identity of any
/// tool is written as it is; a value with a space or a comma is quoted. It throws nothing: a rule it cannot read is
/// left out as a problem naming its file and line, so the browser's build needs no exceptions.
class StyleSheet {
 public:
  /// Reads `sources` in the order given, each rule keeping its origin.
  explicit StyleSheet(const std::vector<StyleSource>& sources);
  /// Reads `sources`, a tool's layer naming only the words in `declared` (the kinds and tags its tool declares) and the
  /// core's: a rule of the tool's layer naming another word is left out as a problem (DS-1337).
  StyleSheet(const std::vector<StyleSource>& sources, const std::set<std::string>& declared);
  /// The rules read, in the order written: the sources as given, then the line.
  const std::vector<StyleRule>& rules() const;
  /// The rules left out, each with its file, its line and why.
  const std::vector<StyleProblem>& problems() const;
  /// The weight of a selector's key: role and node 1, kind, tag and visibility 2, in, from and to 3, id 5; 0 for a key
  /// the language does not have.
  static int weight(const std::string& key);
  /// The word of a layer (core, tool, design, agent, reader) and the layer of a word; false for a word that names none.
  static std::string word(StyleLayer layer);
  static bool named(const std::string& word, StyleLayer& out_layer);
  /// The words the core knows (DS-1337): its roles, its node kinds, its relation kinds and the relations' roles.
  static const std::set<std::string>& coreWords();
  /// The tokens of the viewer's palette a colour may name (DS-1354): the viewer page's, as viewer::ViewerPalette writes
  /// them, kept here so a sheet is read without the palette's values (placer.wasm reads sheets too); a test keeps the
  /// two the same. A colour is #rrggbb or one of these: #rgb or any other word is a broken rule.
  static const std::set<std::string>& tokens();

 private:
  void read(const StyleSource& source, int index);
  void rule(const StyleSource& source, int index, int line, const std::string& text);
  bool selector(const std::string& text, StyleRule& out_rule, std::string& out_why) const;
  static bool property(bool link, const std::string& name, const std::string& value, std::string& out_why);
  static std::vector<std::string> words(const std::string& text);
  static std::vector<std::string> split(const std::string& text, char at);
  static std::string trim(const std::string& text);
  static std::string unquote(const std::string& text);
  static bool colour(const std::string& value);
  static const std::map<std::string, std::string>& takes(bool link);
  static const std::set<std::string>& keys(bool link);
  static bool number(const std::string& value);

  std::vector<StyleRule> rules_;
  std::vector<StyleProblem> problems_;
  const std::set<std::string>* declared_ = nullptr;  ///< the words a tool's layer may name besides the core's, when given
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLESHEET_HPP
