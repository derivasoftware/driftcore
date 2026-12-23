// The memory module's thread rule (CST-00052-1, REQ-00527-1; MEMORY-TEST-CATALOGUE.md section 11): any number of
// threads read one object at once while none writes it, each worker writes only its own arena, and the module holds no
// lock, no atomic and no thread_local. The TSan build of these tests is the check; in other builds they still run.
// Types whose designed header does not exist yet are left out until it does.
// @verifies VER-00631-1
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory_resource>
#include <regex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Region.hpp"
#if __has_include("drift/core/memory/Strings.hpp")
#include "drift/core/memory/Strings.hpp"
#endif
#if __has_include("drift/core/memory/Csr.hpp")
#include "drift/core/memory/Csr.hpp"
#endif
#if __has_include("drift/core/memory/Bitset.hpp")
#include "drift/core/memory/Bitset.hpp"
#endif
#if __has_include("drift/core/memory/WorkerArenas.hpp")
#include "drift/core/memory/WorkerArenas.hpp"
#endif

namespace {

namespace memory = drift::core::memory;

class TestThreadsRuns : public ::testing::Test {
 protected:
  static constexpr std::size_t kThreads = 8;

  /// Runs `read` on kThreads threads at once, each reporting what it read; every report must equal the first.
  static void readTogether(const std::function<std::uint64_t()>& read) {
    std::vector<std::uint64_t> seen(kThreads);
    std::vector<std::thread> threads;
    for (std::size_t t = 0; t < kThreads; ++t) threads.emplace_back([&seen, &read, t] { seen[t] = read(); });
    for (std::thread& t : threads) t.join();
    for (std::size_t t = 1; t < kThreads; ++t) EXPECT_EQ(seen[t], seen[0]) << "thread " << t;
  }
};

TEST_F(TestThreadsRuns, ManyReadersOfOneObjectRaceOnNothing) {
  memory::Region region(64);
  std::vector<memory::Offset<std::uint64_t>> offsets;
  for (std::uint64_t i = 0; i < 1000; ++i) {
    offsets.push_back(region.allocate<std::uint64_t>());
    *region.at(offsets.back()) = i * 7;
  }
  const memory::Region& r = region;
  readTogether([&] {
    std::uint64_t sum = r.used() + r.capacity() + r.highWater() + r.relocations();
    for (const auto& o : offsets) sum += *r.at(o);
    return sum;
  });

  memory::Column<std::uint32_t> column(1);
  for (std::uint32_t i = 0; i < 5000; ++i) column.push(i * 3);
  const memory::Column<std::uint32_t>& c = column;
  readTogether([&] {
    std::uint64_t sum = c.size() + c.capacityRows() + c.relocations();
    for (std::uint32_t i = 0; i < c.size(); ++i) sum += c[i] + c.data()[i];
    return sum;
  });

#if __has_include("drift/core/memory/Strings.hpp")
  memory::Strings strings(1, 16);
  for (int i = 0; i < 2000; ++i) strings.intern("name" + std::to_string(i % 1500));
  const memory::Strings& s = strings;
  readTogether([&] {
    std::uint64_t sum = s.size() + s.blobBytes() + s.slotCount();
    for (int i = 0; i < 1600; ++i) sum += s.find("name" + std::to_string(i));  // finds: present and absent
    for (std::uint32_t id = 0; id < s.size(); ++id) sum += s.view(id).size();
    return sum;
  });
#endif
#if __has_include("drift/core/memory/Csr.hpp")
  memory::Column<std::uint32_t> from(1), to(1);
  for (std::uint32_t i = 0; i < 3000; ++i) {
    from.push(i % 300);
    to.push((i * 17) % 300);
  }
  memory::Csr csr(1, 1);
  csr.build(300, from, to);
  const memory::Csr& g = csr;
  readTogether([&] {
    std::uint64_t sum = g.nodes() + g.edges();
    for (std::uint32_t n = 0; n < g.nodes(); ++n)
      for (std::uint32_t t : g.targets(n)) sum += t * (n + 1);
    return sum;
  });
#endif
#if __has_include("drift/core/memory/Bitset.hpp")
  memory::Bitset bits(10000);
  for (std::uint32_t i = 0; i < 10000; i += 3) bits.set(i);
  const memory::Bitset& b = bits;
  readTogether([&] {
    std::uint64_t sum = b.count() + b.size();
    for (std::uint32_t i = 0; i < b.size(); ++i) sum += b.test(i) ? i : 0;
    b.forEach([&sum](std::uint32_t id) { sum += id; });
    return sum;
  });
#endif
}

TEST_F(TestThreadsRuns, TheModuleHoldsNoLockNoAtomicAndNoThreadLocal) {
  // a static look at every source of the module: no synchronisation inside it, as each worker has
  // an arena of its own. Comments are left out, so a sentence about locks is not a lock.
  const std::regex forbidden(R"(std::(recursive_|shared_|timed_)?mutex|std::atomic|thread_local|#include\s*<(mutex|atomic|shared_mutex)>)");
  const std::filesystem::path root(DRIFTCORE_SOURCE_DIR);
  std::size_t files = 0;
  for (const char* dir : {"include/drift/core/memory", "src/drift/core/memory"}) {
    if (!std::filesystem::exists(root / dir)) continue;
    for (const auto& entry : std::filesystem::directory_iterator(root / dir)) {
      std::ifstream in(entry.path());
      std::stringstream text;
      for (std::string line; std::getline(in, line);) text << line.substr(0, line.find("//")) << "\n";
      ++files;
      std::smatch m;
      const std::string code = text.str();
      EXPECT_FALSE(std::regex_search(code, m, forbidden)) << entry.path().filename() << ": " << m.str();
    }
  }
  EXPECT_GT(files, 0u);
}

#if __has_include("drift/core/memory/WorkerArenas.hpp")
// @verifies VER-00632-1
TEST_F(TestThreadsRuns, WorkersWritingTheirOwnArenasRaceOnNothing) {
  memory::WorkerArenas arenas(kThreads, 256);
  for (int phase = 0; phase < 3; ++phase) {  // several phases, reset between them after the join (TH1)
    std::vector<std::thread> threads;
    for (std::size_t w = 0; w < kThreads; ++w)
      threads.emplace_back([&arenas, w] {
        std::pmr::vector<std::uint64_t> v(&arenas.of(w));
        for (std::uint64_t i = 0; i < 2000; ++i) v.push_back(i ^ w);
        for (std::uint64_t i = 0; i < 2000; ++i) ASSERT_EQ(v[i], i ^ w);
      });
    for (std::thread& t : threads) t.join();
    arenas.reset();  // by the thread that owns the phase, after it ends
  }
}

// @verifies VER-00632-1
TEST_F(TestThreadsRuns, EveryThreadReadsEveryArenaAfterTheJoin) {
  memory::WorkerArenas arenas(kThreads, 256);
  std::vector<std::uint64_t*> blocks(kThreads);
  std::vector<std::thread> writers;
  for (std::size_t w = 0; w < kThreads; ++w)
    writers.emplace_back([&arenas, &blocks, w] {
      auto* p = static_cast<std::uint64_t*>(arenas.of(w).allocate(sizeof(std::uint64_t) * 512, alignof(std::uint64_t)));
      for (std::size_t i = 0; i < 512; ++i) p[i] = w * 1000 + i;
      blocks[w] = p;
    });
  for (std::thread& t : writers) t.join();  // the join is the happens-before (TH2)
  readTogether([&] {
    std::uint64_t sum = 0;
    for (std::size_t w = 0; w < kThreads; ++w)
      for (std::size_t i = 0; i < 512; ++i) sum += blocks[w][i];
    return sum;
  });
}
#endif

}  // namespace
