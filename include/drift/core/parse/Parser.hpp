#ifndef DRIFTCORE_PARSE_PARSER_HPP
#define DRIFTCORE_PARSE_PARSER_HPP

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Language.hpp"
#include "tree_sitter/api.h"

namespace drift {
namespace core {
namespace exec {
class IExecutor;
}  // namespace exec
}  // namespace core
}  // namespace drift

namespace drift {
namespace core {
namespace parse {

/// One parsed file: its path, its text and the concrete syntax tree.
/// One place a file stops being what its language takes (DS-653): where it is, 1-based, the column counted in bytes, and
/// what is wrong there, as ParsedFile::errorDetail says it.
struct FileError {
  int line = 0;
  int column = 0;
  std::string detail;
};

struct ParsedFile {
  std::string path;
  std::string text;              ///< empty when the file is not UTF-8: none of it is read (DS-411)
  std::shared_ptr<TSTree> tree;  ///< freed with ts_tree_delete; the empty tree when the file is not UTF-8
  bool hasSyntaxErrors = false;
  bool hasEncodingError = false;  ///< a byte that is not part of a UTF-8 character: the file is read no further (DS-411)
  int errorLine = 0;              ///< where the file stops parsing, or its first byte that is not UTF-8, 1-based; 0 when it parses
  int errorColumn = 0;            ///< 1-based, counted in bytes
  std::string errorDetail;        ///< what is wrong there: unexpected `text`, missing `token`, or the byte that is not UTF-8
  /// Every place it does not parse, one per error no other error holds, in the order of the text (DS-653), or its byte
  /// that is not UTF-8; the first is errorLine, errorColumn and errorDetail. Empty when it parses. What a tool reports of
  /// them (all, or the first before a cascade) is the tool's.
  std::vector<FileError> errors;
  std::shared_ptr<const Language> language;  ///< the language it was read in: its tree's grammar and its fields (driftcore)
};

/// Wraps the tree-sitter parser for a language it is handed (driftcore): its grammar and its files' extension.
class Parser {
 public:
  /// A parser of `language`, which every file it parses carries.
  /// std::invalid_argument when the language has no grammar, or one this tree-sitter does not read (REQ-00784-1).
  explicit Parser(std::shared_ptr<const Language> language);

  /// The grammar this parser reads with: its symbols name the kinds of node (DS-355). A parsed file carries it
  /// in its tree, so what reads a file is given it with the file and nothing reaches for it (DS-374).
  const TSLanguage& language() const { return *ts_parser_language(parser_.get()); }
  /// A text read into a tree. A text that is not UTF-8 is read no further (DS-411): the file comes back marked at its
  /// first byte that is not part of a character, with the empty tree and no text, so nothing of it reaches the model.
  ParsedFile parseText(const std::string& path, const std::string& text);
  /// Every (path, text) parsed as parseText parses it, one after another in this thread, the files in the order given
  /// (REQ-00400-1): a workspace's files read in one call, each what parsing it alone gives.
  std::vector<ParsedFile> parseAll(const std::vector<std::pair<std::string, std::string>>& texts);
  /// The same files through `executor` (REQ-00520-1): one unit per file, each worker with a parser of its own over this
  /// parser's language, each file's result in its own slot, read back in the order given. A file's parse depends on its
  /// text and its language alone (CST-00521-1), so at any number of jobs the result is the one in this thread gives
  /// (exec's CST-00018-1). The sequential executor is the default a caller gets from ExecutorFactory::of().
  std::vector<ParsedFile> parseAll(const std::vector<std::pair<std::string, std::string>>& texts, const exec::IExecutor& executor);
  /// What the grammar takes at a place of a text (0-based line and column), read from the parse state
  /// after the last token before it: its keywords, "@annotation" and "key: value" (DS-84).
  std::vector<std::string> expectedAt(const std::string& text, int line, int column);
  /// The file at `path` read whole and parsed as parseText does; a file it cannot read throws std::runtime_error.
  ParsedFile parseFile(const std::string& path);
  /// Every file of the language's extension under `directory`, recursively, in path order. A directory it cannot
  /// walk throws std::filesystem::filesystem_error; a file it cannot read, std::runtime_error.
  std::vector<ParsedFile> parseDirectory(const std::string& directory);

 private:
  std::shared_ptr<const Language> language_;
  /// The tree-sitter parser, freed with it: a parser is moved, never copied, with no destructor of its own to write.
  std::unique_ptr<TSParser, void (*)(TSParser*)> parser_;
};

}  // namespace parse
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_PARSE_PARSER_HPP
