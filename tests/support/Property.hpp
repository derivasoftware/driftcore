#ifndef DRIFT_CORE_TEST_PROPERTY_HPP
#define DRIFT_CORE_TEST_PROPERTY_HPP

// The memory module's property tests (MEMORY-TEST-CATALOGUE.md §8): a random sequence of operations applied to a type
// and to a std:: model, compared after every step. Seeded and reproducible; a failure is shrunk to the shortest
// sequence that still fails and printed with its seed; failing seeds are kept as regression cases; the same drivers
// are libFuzzer targets (P2), reading the sequence from the fuzzer's bytes.
//
// A driver is a class with:
//   static constexpr const char* name;
//   Step draw(Rng& rng);                       // the next operation, drawn (it may look at its own state)
//   void apply(const Step& step);              // applies it to the type and to the model; throws Mismatch on a difference
//   void verify();                             // the full comparison (the type against the model, every byte)
//   static std::string describe(const Step&);  // one line, to print a failing sequence
//   static void failAt(std::size_t nth);       // make the nth block request from now fail (0: none), or do nothing
// The driver changes the type first and its model only once the type's call returned, so an exhausted memory that
// escapes a step (std::bad_alloc) must leave the type as its model still says: the strong guarantee, checked by a full
// verify() after every failed step.
// A step is a kind and three numbers; apply() reads them modulo what is legal now, so ANY sequence (shrunk, or decoded
// from fuzzer bytes) is a valid one.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <new>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace test {

using Rng = std::mt19937_64;

struct Step {
  std::uint8_t kind = 0;
  std::uint64_t a = 0;
  std::uint64_t b = 0;
  std::uint64_t c = 0;
  std::uint8_t fail = 0;  ///< the block request of this step that fails (1, 2, 3), or 0 for none
};

/// A difference between the type and its model.
class Mismatch : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// How a run is sized: the seed and the number of steps, from DRIFT_PROPERTY_SEED and DRIFT_PROPERTY_STEPS when set
/// (the nightly job sets millions and a fresh seed), else a fixed seed and the merge-request size, so a run is the
/// same on every machine.
struct Settings {
  std::uint64_t seed = 1;
  std::uint64_t steps = 100000;
  std::uint64_t verifyEvery = 1024;  ///< the full comparison every so many steps, and at the end
  std::uint64_t failEvery = 16;     ///< one step in so many makes one of its block requests fail (0: never)
  static Settings fromEnv(std::uint64_t defaultSteps = 100000) {
    Settings s;
    s.steps = defaultSteps;
    if (const char* seed = std::getenv("DRIFT_PROPERTY_SEED")) s.seed = std::strtoull(seed, nullptr, 10);
    if (const char* steps = std::getenv("DRIFT_PROPERTY_STEPS")) s.steps = std::strtoull(steps, nullptr, 10);
    return s;
  }
};

/// Applies one step, with its block failure if it has one; a std::bad_alloc it lets out is the failure it was asked
/// for, and the object must be as before (the full comparison). Throws Mismatch, or whatever else escaped.
template <class Driver>
void step(Driver& driver, const Step& s) {
  if (s.fail == 0) {
    driver.apply(s);
    return;
  }
  Driver::failAt(s.fail);
  try {
    driver.apply(s);
  } catch (const std::bad_alloc&) {
    Driver::failAt(0);
    driver.verify();  // unchanged: the model was not told of the step
    return;
  } catch (...) {
    Driver::failAt(0);
    throw;
  }
  Driver::failAt(0);
}

/// Replays a sequence on a fresh driver; "" when it passes, else what differed and at which step.
template <class Driver>
std::string replay(const std::vector<Step>& steps, std::uint64_t verifyEvery = 1) {
  Driver driver;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    try {
      step(driver, steps[i]);
      if (verifyEvery && (i + 1) % verifyEvery == 0) driver.verify();
    } catch (const std::exception& e) {
      return "step " + std::to_string(i) + " (" + Driver::describe(steps[i]) + "): " + e.what();
    }
  }
  try {
    driver.verify();
  } catch (const std::exception& e) {
    return std::string("at the end: ") + e.what();
  }
  return "";
}

/// The shortest sequence found that still fails (delta debugging: chunks removed while it keeps failing), within a
/// budget of replays so a failure late in a long run still reports in reasonable time (the seed reproduces it whole).
template <class Driver>
std::vector<Step> shrink(std::vector<Step> failing, std::size_t budget = 4000) {
  for (std::size_t chunk = failing.size() / 2; chunk >= 1 && budget > 0;) {
    bool removed = false;
    for (std::size_t at = 0; at + chunk <= failing.size() && budget > 0; --budget) {
      std::vector<Step> fewer(failing.begin(), failing.begin() + static_cast<std::ptrdiff_t>(at));
      fewer.insert(fewer.end(), failing.begin() + static_cast<std::ptrdiff_t>(at + chunk), failing.end());
      if (!replay<Driver>(fewer).empty()) {
        failing.swap(fewer);
        removed = true;
      } else {
        at += chunk;
      }
    }
    if (!removed) chunk /= 2;
  }
  return failing;
}

/// A run: steps drawn from the seed and applied as they are drawn; on a failure, the sequence up to it shrunk and
/// returned in the message with the seed. "" when every step agreed with the model.
template <class Driver>
std::string run(const Settings& settings) {
  Rng rng(settings.seed);
  Driver driver;
  std::vector<Step> done;
  done.reserve(static_cast<std::size_t>(settings.steps));
  for (std::uint64_t i = 0; i < settings.steps; ++i) {
    done.push_back(driver.draw(rng));
    if (settings.failEvery && rng() % settings.failEvery == 0) done.back().fail = static_cast<std::uint8_t>(1 + rng() % 3);
    try {
      step(driver, done.back());
      if ((i + 1) % settings.verifyEvery == 0) driver.verify();
    } catch (const std::exception& e) {
      std::ostringstream out;
      out << Driver::name << ": seed " << settings.seed << ", step " << i << ": " << e.what() << "\n";
      const std::vector<Step> shortest = shrink<Driver>(done);
      out << "shortest failing sequence (" << shortest.size() << " steps): " << replay<Driver>(shortest) << "\n";
      for (const Step& s : shortest) out << "  " << Driver::describe(s) << "\n";
      return out.str();
    }
  }
  try {
    driver.verify();
  } catch (const std::exception& e) {
    return std::string(Driver::name) + ": seed " + std::to_string(settings.seed) + ", at the end: " + e.what();
  }
  return "";
}

/// The seeds a failure was once found with, kept as regression cases: one "seed steps" pair per line, # comments.
inline std::vector<Settings> seedsIn(const std::string& path) {
  std::vector<Settings> out;
  std::ifstream in(path);
  for (std::string line; std::getline(in, line);) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream fields(line);
    Settings s;
    if (fields >> s.seed >> s.steps) out.push_back(s);
  }
  return out;
}

/// A libFuzzer target's body: the fuzzer's bytes read as a sequence (a kind byte and three little numbers per step);
/// a difference aborts, so the fuzzer keeps the input.
template <class Driver>
int fuzz(const std::uint8_t* data, std::size_t size) {
  std::vector<Step> steps;
  for (std::size_t i = 0; i + 7 <= size; i += 7) {
    Step s;
    s.kind = data[i] & 0x3F;
    s.fail = static_cast<std::uint8_t>(data[i] >> 6);  // the top two bits: a block failure now and then
    s.a = data[i + 1] | (static_cast<std::uint64_t>(data[i + 2]) << 8);
    s.b = data[i + 3] | (static_cast<std::uint64_t>(data[i + 4]) << 8);
    s.c = data[i + 5] | (static_cast<std::uint64_t>(data[i + 6]) << 8);
    steps.push_back(s);
  }
  const std::string failed = replay<Driver>(steps, 64);
  if (!failed.empty()) {
    std::fprintf(stderr, "%s: %s\n", Driver::name, failed.c_str());
    std::abort();
  }
  return 0;
}

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_PROPERTY_HPP
