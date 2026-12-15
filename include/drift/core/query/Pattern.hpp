#ifndef DRIFTCORE_QUERY_PATTERN_HPP
#define DRIFTCORE_QUERY_PATTERN_HPP

#include <string>

#include "drift/core/query/Naming.hpp"

namespace drift {
namespace core {
namespace query {

/// One pattern of a view's include or exclude, read once (REQ-01663-1): one reading for every kind of view. It is an
/// identity; a prefix with * over the identity or the scope (`p@m::*` is p@m and everything in it); a container named
/// as such, which takes what it holds at any depth; or a template written without its arity. What it is written as is
/// decided when it is built, so taking an entity compares its identity and scope with what was read, and builds no
/// text. The core holds no notion of a container: whether the text names one is the tool's answer, from its kinds.
class Pattern {
 public:
  /// `text` read with the tool's `naming`; `namesContainer` whether the tool holds the text as a container's identity.
  Pattern(std::string text, bool namesContainer, Naming naming);
  /// Whether an entity of identity `id`, written in `scope`, falls under the pattern.
  bool takes(const std::string& id, const std::string& scope) const;

  /// What was read, for a tool that finds the pattern's candidates through its own indexes.
  const std::string& text() const { return text_; }
  bool prefix() const { return prefix_; }
  bool container() const { return container_; }
  /// A prefix: what comes before the *; a container: it and the separator after it; else empty.
  const std::string& start() const { return start_; }
  /// A prefix ending in the separator: the container before it, whose own entities it takes; else empty.
  const std::string& whole() const { return whole_; }

 private:
  std::string text_;        // as written: the identity it names, a container, or a template without its arity
  Naming naming_;           // the tool's separator and template mark
  bool prefix_ = false;     // written with a * at the end
  bool container_ = false;  // names a container, as the tool says
  std::string start_;
  std::string whole_;
};

}  // namespace query
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_QUERY_PATTERN_HPP
