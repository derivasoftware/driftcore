#include "drift/core/parse/Lookahead.hpp"

#include <algorithm>
#include <cctype>

namespace drift {
namespace core {
namespace parse {

Lookahead::Lookahead(const TSLanguage& grammar, TSStateId state, const std::vector<std::pair<std::string, std::string>>& symbolWords) {
  TSLookaheadIterator* it = ts_lookahead_iterator_new(&grammar, state);
  if (!it) return;
  std::vector<bool> taken(symbolWords.size(), false);
  while (ts_lookahead_iterator_next(it)) {
    const TSSymbol symbol = ts_lookahead_iterator_current_symbol(it);
    const std::string name = ts_lookahead_iterator_current_symbol_name(it);
    const TSSymbolType type = ts_language_symbol_type(&grammar, symbol);
    for (std::size_t i = 0; i < symbolWords.size(); ++i)
      if (name == symbolWords[i].first) taken[i] = true;
    if (type == TSSymbolTypeAnonymous && !name.empty() && std::isalpha(static_cast<unsigned char>(name[0])) &&
        std::find(keywords_.begin(), keywords_.end(), name) == keywords_.end())
      keywords_.push_back(name);
  }
  ts_lookahead_iterator_delete(it);
  std::sort(keywords_.begin(), keywords_.end());
  for (std::size_t i = 0; i < symbolWords.size(); ++i)
    if (taken[i] && std::find(symbols_.begin(), symbols_.end(), symbolWords[i].second) == symbols_.end())
      symbols_.push_back(symbolWords[i].second);
}

std::vector<std::string> Lookahead::words() const {
  std::vector<std::string> words = keywords_;
  words.insert(words.end(), symbols_.begin(), symbols_.end());
  return words;
}

// the one place the core still knows DriftSpec's words: for a language that hands none, until every language does
const std::vector<std::pair<std::string, std::string>>& Lookahead::symbolWordsOf(const Language& language) {
  static const std::vector<std::pair<std::string, std::string>> kTransitional = {{"@", "@annotation"}, {"name", "key: value"}};
  return language.symbolWords ? *language.symbolWords : kTransitional;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
