#include "drift/core/query/Pattern.hpp"

#include <utility>

namespace drift {
namespace core {
namespace query {

// what the pattern is written as, read once: a prefix keeps what comes before its *, and the container a trailing
// separator names; a name the tool holds as a container keeps it with the separator after it
Pattern::Pattern(std::string text, bool namesContainer, Naming naming) : text_(std::move(text)), naming_(std::move(naming)) {
  const std::string& sep = naming_.separator;
  if (!text_.empty() && text_.back() == '*') {
    prefix_ = true;
    start_ = text_.substr(0, text_.size() - 1);
    if (!sep.empty() && start_.size() > sep.size() && start_.compare(start_.size() - sep.size(), sep.size(), sep) == 0)
      whole_ = start_.substr(0, start_.size() - sep.size());
    return;
  }
  if (namesContainer) {
    container_ = true;
    start_ = text_ + sep;
  }
}

bool Pattern::takes(const std::string& id, const std::string& scope) const {
  if (id == text_) return true;  // its identity
  // a prefix, over the identity or the scope; one ending in the separator takes what is written in the container before it
  if (prefix_) return id.rfind(start_, 0) == 0 || scope.rfind(start_, 0) == 0 || (!whole_.empty() && scope == whole_);
  // a container, what it holds at any depth
  if (container_) return scope == text_ || scope.rfind(start_, 0) == 0;
  // a template written without its arity
  if (naming_.templateMark == '\0') return false;
  const auto mark = id.find(naming_.templateMark);
  return mark == text_.size() && id.compare(0, mark, text_) == 0;
}

}  // namespace query
}  // namespace core
}  // namespace drift
