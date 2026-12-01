// Csr's property driver as a libFuzzer target (MEMORY-TEST-CATALOGUE.md section 8, P2): the fuzzer's bytes are the
// operation sequence, a difference from the model or a sanitizer report ends the run. Built with -DDRIFTCORE_FUZZ=ON.
// Written ahead of the code: until Csr.hpp exists, the target accepts every input.
#include <cstddef>
#include <cstdint>

#if __has_include("drift/core/memory/Csr.hpp")
#include "../../support/memory/CsrDriver.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  return drift::core::test::fuzz<drift::core::test::CsrDriver>(data, size);
}
#else
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t*, std::size_t) { return 0; }
#endif
