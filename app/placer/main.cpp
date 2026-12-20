// placer.wasm: the core's placer for the viewer's page (DS-1349), viewer::PagePlacer built for the browser with the
// packing engine alone. The page hands it text through its memory, not through the stack of a call: it asks for a
// buffer, writes the UTF-8 there and names its length. Every entry answers, none aborts: a broken scene or ask is
// refused with its error, read back the same way.
//   placer_input(size)  -> where to write `size` bytes
//   placer_load(size)   -> the scene's node count, -1 when it cannot be placed (placer_error says why)
//   placer_place(size)  -> 1 when placed, 0 when refused; placer_result() then holds 4 + 5 * nodes doubles
//   placer_looks()      -> the looks the last placement resolved, JSON (DS-1336); placer_looks_size() its length
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/viewer/PagePlacer.hpp"

namespace {
std::vector<char> input;
std::unique_ptr<drift::core::viewer::PagePlacer> placer;
std::string error;
}  // namespace

extern "C" {

__attribute__((used, visibility("default"))) char* placer_input(int size) {
  input.resize(size > 0 ? static_cast<std::size_t>(size) : 1);
  return input.data();
}

__attribute__((used, visibility("default"))) int placer_load(int size) {
  const std::size_t n = size > 0 && static_cast<std::size_t>(size) <= input.size() ? static_cast<std::size_t>(size) : 0;
  placer = std::make_unique<drift::core::viewer::PagePlacer>(std::string_view(input.data(), n));
  if (placer->ready()) return placer->nodes();
  error = placer->error();
  placer.reset();
  return -1;
}

__attribute__((used, visibility("default"))) int placer_place(int size) {
  if (!placer) {
    error = "no scene is loaded";
    return 0;
  }
  const std::size_t n = size > 0 && static_cast<std::size_t>(size) <= input.size() ? static_cast<std::size_t>(size) : 0;
  if (placer->place(std::string_view(input.data(), n))) return 1;
  error = placer->error();
  return 0;
}

__attribute__((used, visibility("default"))) const double* placer_result() { return placer ? placer->result().data() : nullptr; }

__attribute__((used, visibility("default"))) int placer_result_size() {
  return placer ? static_cast<int>(placer->result().size()) : 0;
}

__attribute__((used, visibility("default"))) const char* placer_looks() { return placer ? placer->looks().c_str() : ""; }

__attribute__((used, visibility("default"))) int placer_looks_size() { return placer ? static_cast<int>(placer->looks().size()) : 0; }

__attribute__((used, visibility("default"))) const char* placer_error() { return error.c_str(); }

__attribute__((used, visibility("default"))) int placer_error_size() { return static_cast<int>(error.size()); }
}
