#include "drift/core/parse/Parser.hpp"

#include <memory>

#include "drift/core/exec/IExecutor.hpp"
#include "drift/core/exec/IUnit.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"
#include "drift/core/exec/Slots.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Lookahead.hpp"
#include "drift/core/parse/SyntaxError.hpp"
#include "drift/core/text/Utf8.hpp"

namespace drift {
namespace core {
namespace parse {

Parser::Parser(std::shared_ptr<const Language> language) : language_(std::move(language)), parser_(ts_parser_new(), ts_parser_delete) {
  // tree-sitter takes no grammar as one and refuses one made for another version; either would crash on the first text
  if (!language_ || !language_->grammar) throw std::invalid_argument("a parser needs a language with a grammar");
  if (!ts_parser_set_language(parser_.get(), language_->grammar))
    throw std::invalid_argument("the grammar was generated for a version of tree-sitter this one does not read");
}

ParsedFile Parser::parseText(const std::string& path, const std::string& text) {
  const std::size_t bad = drift::core::text::Utf8::invalidAt(text);
  if (bad != std::string::npos) {
    // not UTF-8 (DS-411): marked at the first byte that is not part of a character, its line and its column in bytes
    // counted from 1 as a syntax error's are; read no further, so none of its text reaches the model or a writer
    ParsedFile file;
    file.path = path;
    file.language = language_;
    file.hasEncodingError = true;
    const std::size_t lineStart = text.rfind('\n', bad);  // the byte is no new line: a new line is ASCII
    file.errorLine = 1 + static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(bad), '\n'));
    file.errorColumn = 1 + static_cast<int>(lineStart == std::string::npos ? bad : bad - lineStart - 1);
    char byte[8];
    std::snprintf(byte, sizeof byte, "0x%02X", static_cast<unsigned>(static_cast<unsigned char>(text[bad])));
    file.errorDetail = std::string("byte ") + byte + " is not part of a character";
    file.tree = std::shared_ptr<TSTree>(ts_parser_parse_string(parser_.get(), nullptr, "", 0), ts_tree_delete);
    file.errors = {{file.errorLine, file.errorColumn, file.errorDetail}};
    return file;
  }
  // a file written on Windows ends its lines in CRLF: read as LF, so no text the model keeps ends in a
  // carriage return; lines and columns stay where they were (DS-315)
  // a text with no carriage return is read as it is; one with them is copied in runs between them, not a byte at a
  // time, and the text is moved into the file, not copied again (REQ-00376-1)
  std::string read;
  if (text.find('\r') == std::string::npos) {
    read = text;
  } else {
    read.reserve(text.size());
    std::size_t from = 0;
    for (std::size_t cr = text.find('\r'); cr != std::string::npos; cr = text.find('\r', cr + 1)) {
      if (cr + 1 < text.size() && text[cr + 1] == '\n') {
        read.append(text, from, cr - from);
        from = cr + 1;
      }
    }
    read.append(text, from, std::string::npos);
  }
  ParsedFile file;
  file.path = path;
  file.language = language_;
  file.text = std::move(read);
  const std::string& kept = file.text;  // the text as read, where the file keeps it
  TSTree* raw = ts_parser_parse_string(parser_.get(), nullptr, kept.c_str(), static_cast<uint32_t>(kept.size()));
  file.tree = std::shared_ptr<TSTree>(raw, ts_tree_delete);
  file.hasSyntaxErrors = ts_node_has_error(ts_tree_root_node(raw));
  if (!file.hasSyntaxErrors) return file;
  const SyntaxError syntax(kept, *language_);
  if (!syntax.place(ts_tree_root_node(raw), file)) {
    file.errorLine = 1;  // an error the walk cannot place: the file, as before
    file.errorColumn = 1;
  }
  file.errors = syntax.every(ts_tree_root_node(raw));
  if (file.errors.empty() || file.errors.front().line != file.errorLine || file.errors.front().column != file.errorColumn)
    file.errors.insert(file.errors.begin(), {file.errorLine, file.errorColumn, file.errorDetail});  // the first, always
  return file;
}

std::vector<std::string> Parser::expectedAt(const std::string& text, int line, int column) {
  TSTree* tree = ts_parser_parse_string(parser_.get(), nullptr, text.c_str(), static_cast<uint32_t>(text.size()));
  const TSNode root = ts_tree_root_node(tree);
  const TSPoint at{static_cast<uint32_t>(line), static_cast<uint32_t>(column)};
  // the last token that ends at or before the place: the state after it is what comes next
  TSNode leaf = ts_node_descendant_for_point_range(root, at, at);
  while (!ts_node_is_null(leaf) && ts_node_child_count(leaf) > 0) leaf = ts_node_child(leaf, 0);
  auto before = [&at](TSNode n) {
    const TSPoint end = ts_node_end_point(n);
    return end.row < at.row || (end.row == at.row && end.column <= at.column);
  };
  TSNode last = {};
  TSTreeCursor cursor = ts_tree_cursor_new(root);
  for (bool more = true; more;) {  // walk the leaves in order, keeping the last one before the place
    const TSNode n = ts_tree_cursor_current_node(&cursor);
    if (ts_node_child_count(n) == 0 && before(n) && std::string(ts_node_type(n)) != "comment") last = n;
    if (ts_tree_cursor_goto_first_child(&cursor)) continue;
    while (!ts_tree_cursor_goto_next_sibling(&cursor)) {
      if (!ts_tree_cursor_goto_parent(&cursor)) {
        more = false;
        break;
      }
    }
  }
  ts_tree_cursor_delete(&cursor);
  const TSStateId state = ts_node_is_null(last) ? 1 : ts_node_next_parse_state(last);
  std::vector<std::string> words = Lookahead(*ts_tree_language(tree), state, Lookahead::symbolWordsOf(*language_)).words();
  ts_tree_delete(tree);
  return words;
}

std::vector<ParsedFile> Parser::parseAll(const std::vector<std::pair<std::string, std::string>>& texts) {
  return parseAll(texts, exec::SequentialExecutor());  // one after another in this thread (REQ-00400-1)
}

namespace {

/// One file of a workspace, parsed by the parser of the worker that runs it, into its own slot (REQ-00520-1): the texts
/// and the language are read only for the whole phase, and no parser is shared between workers.
class ParseUnit : public exec::IUnit {
 public:
  ParseUnit(const std::vector<std::pair<std::string, std::string>>& texts, const std::vector<Parser*>& parsers,
            exec::Slots<ParsedFile>& out)
      : texts_(texts), parsers_(parsers), out_(out) {}
  void run(std::size_t i, std::size_t worker) const override { out_.at(i) = parsers_.at(worker)->parseText(texts_[i].first, texts_[i].second); }

 private:
  const std::vector<std::pair<std::string, std::string>>& texts_;
  const std::vector<Parser*>& parsers_;
  exec::Slots<ParsedFile>& out_;
};

}  // namespace

std::vector<ParsedFile> Parser::parseAll(const std::vector<std::pair<std::string, std::string>>& texts, const exec::IExecutor& executor) {
  // a parser per worker, made before the phase: worker 0 is this one, the others read the same language
  std::vector<std::unique_ptr<Parser>> own;
  std::vector<Parser*> parsers{this};
  for (std::size_t w = 1; w < executor.jobs(); ++w) {
    own.push_back(std::make_unique<Parser>(language_));
    parsers.push_back(own.back().get());
  }
  exec::Slots<ParsedFile> out(texts.size());
  executor.forEach(texts.size(), ParseUnit(texts, parsers, out));
  std::vector<ParsedFile> files;  // moved out in the order given, not copied: -j1 costs what the loop of parseText did
  files.reserve(texts.size());
  for (std::size_t i = 0; i < texts.size(); ++i) files.push_back(std::move(out.at(i)));
  return files;
}

ParsedFile Parser::parseFile(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw std::runtime_error("cannot read " + path);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return parseText(path, buffer.str());
}

std::vector<ParsedFile> Parser::parseDirectory(const std::string& directory) {
  std::vector<std::string> paths;
  for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
    // written with '/' on every system, so a file's path and the order of the files are the same on Windows (DS-913)
    if (entry.is_regular_file() && entry.path().extension() == language_->extension) paths.push_back(entry.path().generic_string());
  }
  std::sort(paths.begin(), paths.end());
  std::vector<ParsedFile> files;
  for (const auto& path : paths) files.push_back(parseFile(path));
  return files;
}

}  // namespace parse
}  // namespace core
}  // namespace drift
