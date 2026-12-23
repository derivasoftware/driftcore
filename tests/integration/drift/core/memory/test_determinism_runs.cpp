// Determinism (the constraint on bytes): the same operations give the same ids, offsets and bytes in every run, at any
// number of workers, and on every platform: a digest of a reference build is pinned here, so the Linux and the
// WebAssembly builds of this test compare against the same value.
// @verifies VER-00640-1
#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Strings.hpp"

using namespace drift::core::memory;

namespace {
constexpr std::uint64_t kReference = 7365411758818105817ull;  // the reference build's digest, from Linux

std::uint64_t digest(const void* data, std::size_t size, std::uint64_t h = 1469598103934665603ull) {
  const auto* p = static_cast<const unsigned char*>(data);
  for (std::size_t i = 0; i < size; ++i) h = (h ^ p[i]) * 1099511628211ull;  // FNV-1a over the bytes
  return h;
}

std::vector<std::string> names() {
  std::vector<std::string> out;
  for (int p = 0; p < 20; ++p)
    for (int c = 0; c < 15; ++c) out.push_back("ws@p" + std::to_string(p) + "::C" + std::to_string(c));
  return out;
}

// one reference build: a region of rows, interned names, a relation and a set
std::uint64_t build(std::size_t workers) {
  // names interned by `workers` interners, a slice each, absorbed in worker order
  const std::vector<std::string> all = names();
  std::vector<Strings> parts(workers);
  for (std::size_t i = 0; i < all.size(); ++i) parts[i * workers / all.size()].intern(all[i]);
  Strings merged;
  for (const Strings& part : parts) merged.absorb(part);
  Region rows(64);
  Column<std::uint32_t> from, to;
  for (std::uint32_t i = 0; i < merged.size(); ++i) {
    *rows.at(rows.allocate<std::uint32_t>()) = i;
    rows.allocate<char>(i % 3);  // padding, zero-filled
    from.push(i);
    to.push((i * 7) % merged.size());
  }
  Csr csr;
  csr.build(merged.size(), from, to);
  Bitset set(merged.size());
  for (std::uint32_t i = 0; i < merged.size(); i += 3) set.set(i);
  std::uint64_t h = digest(rows.data(), rows.used());
  for (std::uint32_t i = 0; i < merged.size(); ++i) h = digest(merged.view(i).data(), merged.view(i).size(), h);
  for (std::uint32_t n = 0; n < csr.nodes(); ++n)
    for (std::uint32_t t : csr.targets(n)) h = digest(&t, sizeof t, h);
  std::uint32_t members = set.count();
  return digest(&members, sizeof members, h);
}
}  // namespace

TEST(TestDeterminismRuns, TheSameOperationsGiveTheSameBytesAtAnyNumberOfWorkers) {
  const std::uint64_t one = build(1);
  EXPECT_EQ(build(1), one);  // the same run twice
  EXPECT_EQ(build(2), one);
  EXPECT_EQ(build(8), one);
}

TEST(TestDeterminismRuns, TheReferenceDumpIsTheSameOnLinuxAndWasm) {
  // pinned from this test's first run; a change of value is a change of the module's bytes, to be declared
  EXPECT_EQ(build(1), kReference);
}
