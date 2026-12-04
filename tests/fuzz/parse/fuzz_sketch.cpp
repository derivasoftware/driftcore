// A file a user wrote, in the fixture language (DCD-09): parsed, its errors read, every node of its tree read. Any
// bytes must end in an answer, never in a sanitizer report. Built with -DDRIFTCORE_FUZZ=ON.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/TreeReader.hpp"
#include "sketch/Language.hpp"

namespace parse = drift::core::parse;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  static parse::Parser parser(sketch::language());
  const std::string text(reinterpret_cast<const char*>(data), size);
  const parse::ParsedFile file = parser.parseText("fuzz.sk", text);
  if (file.hasSyntaxErrors != !file.errors.empty() && !file.hasEncodingError) std::abort();
  const parse::TreeReader reader(file);
  std::vector<TSNode> left{reader.root()};
  while (!left.empty()) {
    const TSNode node = left.back();
    left.pop_back();
    if (reader.textOf(node).size() > file.text.size()) std::abort();
    parse::TreeReader::spanOf(node);
    for (std::uint32_t i = 0; i < ts_node_child_count(node); ++i) left.push_back(ts_node_child(node, i));
  }
  parser.expectedAt(text, static_cast<int>(size % 7), static_cast<int>(size % 31));
  return 0;
}
