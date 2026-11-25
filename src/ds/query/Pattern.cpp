#include "ds/query/Pattern.hpp"

#include <utility>

namespace ds {
namespace query {

Pattern::Pattern(const graph::Graph& graph, std::string text, std::string separator) : text_(std::move(text)) {
  if (!text_.empty() && text_.back() == '*') {
    prefix_ = true;
    start_ = text_.substr(0, text_.size() - 1);
    const std::size_t n = separator.size();
    if (start_.size() > n && start_.compare(start_.size() - n, n, separator) == 0) whole_ = start_.substr(0, start_.size() - n);
    return;
  }
  const graph::Entity* named = graph.find(text_);
  if (named && graph.kinds().isA(named->kind, kind::Base::Container)) {
    container_ = true;
    start_ = text_ + separator;
  }
}

bool Pattern::takes(const graph::Entity& entity) const {
  if (entity.id == text_) return true;
  if (prefix_) return entity.id.rfind(start_, 0) == 0 || entity.scope.rfind(start_, 0) == 0 || (!whole_.empty() && entity.scope == whole_);
  if (container_) return entity.scope == text_ || entity.scope.rfind(start_, 0) == 0;
  const auto lt = entity.id.find('<');
  return lt == text_.size() && entity.id.compare(0, lt, text_) == 0;
}

}  // namespace query
}  // namespace ds
