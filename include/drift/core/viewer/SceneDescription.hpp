#ifndef DRIFTCORE_VIEWER_SCENEDESCRIPTION_HPP
#define DRIFTCORE_VIEWER_SCENEDESCRIPTION_HPP

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/emit/Sink.hpp"
#include "drift/core/format/Description.hpp"
#include "drift/core/layout/Box.hpp"
#include "drift/core/scene/IIdentities.hpp"
#include "drift/core/scene/Map.hpp"
#include "drift/core/scene/PlacedScene.hpp"
#include "drift/core/scene/Looks.hpp"
#include "drift/core/scene/SceneDocument.hpp"
#include "drift/core/scene/StyleProblem.hpp"
#include "drift/core/scene/StyleSheet.hpp"
#include "drift/core/scene/Vocabulary.hpp"

namespace drift {
namespace core {
namespace viewer {

/// The scene, for the viewer (ds render -f json, and the scene inside the viewer's page), moved from ds by DS-1071:
/// every record an array whose columns "fields" names, and a node, a behaviour or a link named by its index, so the
/// document says how to read itself. The keys of the one record with keys, the document itself, are written in byte
/// order. It refers to the document and the identities it is given, which outlive it. The document is placed here,
/// every member and then private members hidden following it, and written with those boxes, each node's measures and
/// the profile, for the browser's placer to place it again (DS-1349); its tool gives no box (DS-1348). A document that declares its words (kinds or tags) is
/// written with each node's role, tags and parts, each link's role, a row's label composed by the core and categories
/// from the kinds; it throws std::invalid_argument when those declarations are broken (DS-1335). One that declares
/// none is written as before. A document that carries style sources (DS-1336) is placed by the looks its rules
/// resolve to and written with them: the sources, the rules, each distinct look once and each node's and link's look
/// by its index; one that carries none is written as before.
class SceneDescription : public drift::core::format::ADescription {
 public:
  SceneDescription(const drift::core::scene::SceneDocument& document, const drift::core::scene::IIdentities& identities);
  std::string name() const override;
  /// What the tool says on its output as warnings (DS-1336): each rule its sheet could not read, then each rule that
  /// matches nothing, with where it is written; none for a document without style sources.
  std::vector<drift::core::scene::StyleProblem> warnings() const;

 private:
  void say(drift::core::emit::ISink& out_sink) const override;
  /// The index of a node, of a requirement; -1 when there is none.
  int node(const std::string& id) const;
  int requirement(const std::string& id) const;
  /// The index of the behaviour a sequence is (X::sequence or X::sequence/scenario), landed where the map
  /// says; -1 when none.
  int behaviourOf(const std::string& sequence) const;
  /// A box as its four whole numbers: x, y, w, h.
  static void box(const drift::core::layout::Box& b, drift::core::emit::ISink& out_sink);
  static void texts(const std::vector<std::string>& texts, drift::core::emit::ISink& out_sink);
  /// The profile the scene was placed with, as the field "placement" (DS-1349).
  static void placement(const drift::core::scene::PlacementProfile& p, drift::core::emit::ISink& out_sink);
  /// A node's role, tags and parts, appended to its record when the document declares its words (DS-1335).
  void words(const drift::core::scene::Node& n, drift::core::emit::ISink& out_sink) const;
  /// The field "looks": sources, rules, distinct looks, problems and the rules that match nothing (DS-1336).
  void looks(drift::core::emit::ISink& out_sink) const;
  /// The reader's page as the document declares it, as the field "view" (REQ-01826-1).
  static void view(const drift::core::scene::SceneView& v, drift::core::emit::ISink& out_sink);
  static void pairs(const std::vector<std::pair<std::string, std::string>>& pairs, drift::core::emit::ISink& out_sink);

  const drift::core::scene::SceneDocument& document_;
  const drift::core::scene::IIdentities& identities_;
  std::map<std::string, int> nodeAt_;         ///< each node's index
  std::map<std::string, int> behaviourAt_;    ///< "subject / scenario" -> its index
  std::map<std::string, int> requirementAt_;  ///< each requirement's index
  drift::core::scene::Map landing_;                        ///< where a link's sequence lands: the behaviour it is
  drift::core::scene::PlacedScene full_;                   ///< placed: every member drawn
  drift::core::scene::PlacedScene lean_;                   ///< placed: private members hidden, following full_
  std::optional<drift::core::scene::Vocabulary> words_;    ///< the words the document declares, when it declares any (DS-1335)
  std::vector<drift::core::scene::StyleSource> sources_;  ///< the core's layer, then the document's (DS-1337)
  std::optional<drift::core::scene::StyleSheet> sheet_;    ///< its style sources read, when it carries any (DS-1336)
  drift::core::scene::Looks looks_;                        ///< what they resolve to
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_SCENEDESCRIPTION_HPP
