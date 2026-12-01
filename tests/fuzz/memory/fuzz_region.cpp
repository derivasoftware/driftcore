// Region's property driver as a libFuzzer target (MEMORY-TEST-CATALOGUE.md §8, P2): the fuzzer's bytes are the
// operation sequence, a difference from the model or a sanitizer report ends the run. Built with -DDRIFTCORE_FUZZ=ON.
#include <cstddef>
#include <cstdint>

#include "../../property/drift/core/memory/RegionDriver.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  return drift::core::test::fuzz<drift::core::test::RegionDriver>(data, size);
}
