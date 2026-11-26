#include "drift/core/render/Notation.hpp"

#include <cctype>

namespace drift {
namespace core {
namespace render {

Notation& Notation::badge(const std::string& classifier, const std::string& letter) {
  badges_[classifier] = letter;
  return *this;
}

Notation& Notation::plainBadge(const std::string& letter, const std::string& abstractLetter) {
  plain_ = letter;
  plainAbstract_ = abstractLetter;
  return *this;
}

Notation& Notation::shape(const std::string& kind, Shape shape) {
  shapes_[kind] = shape;
  return *this;
}

Notation& Notation::edge(const std::string& kind, const EdgeStyle& edge) {
  edges_[kind] = edge;
  return *this;
}

Notation& Notation::actor(const std::string& classifier) {
  actors_.insert(classifier);
  return *this;
}

Notation& Notation::members(const std::string& sectionKind) {
  members_.insert(sectionKind);
  return *this;
}

Notation& Notation::curved(const std::string& diagramKind) {
  curved_.insert(diagramKind);
  return *this;
}

Notation& Notation::badged(const std::string& kind) {
  badged_.insert(kind);
  return *this;
}

Notation& Notation::dashed(const std::string& kind) {
  dashed_.insert(kind);
  return *this;
}

Notation& Notation::leastWidth(int units) {
  leastWidth_ = units;
  return *this;
}

Notation& Notation::kindClasses(const std::string& kind, const std::string& classes) {
  kindClasses_[kind] = classes;
  return *this;
}

Notation& Notation::classifierPrefix(const std::string& prefix) {
  classifierPrefix_ = prefix;
  return *this;
}

std::string Notation::classesOf(const std::string& kind) const {
  const auto c = kindClasses_.find(kind);
  return c == kindClasses_.end() ? "pr-" + kind : c->second;
}

std::string Notation::badgeOf(const std::string& classifier, bool abstract) const {
  if (classifier.empty()) return abstract ? plainAbstract_ : plain_;
  const auto b = badges_.find(classifier);
  return b != badges_.end() ? b->second : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(classifier[0]))));
}

Notation::Shape Notation::shapeOf(const std::string& kind) const {
  const auto s = shapes_.find(kind);
  return s == shapes_.end() ? Shape::plain : s->second;
}

const EdgeStyle& Notation::edgeOf(const std::string& kind) const {
  const auto e = edges_.find(kind);
  return e == edges_.end() ? plainEdge_ : e->second;
}

}  // namespace render
}  // namespace core
}  // namespace drift
