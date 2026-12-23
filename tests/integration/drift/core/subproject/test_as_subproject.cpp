#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <system_error>

namespace {

/// A project that takes driftcore as a subproject keeps its own options (REQ-00846-1): driftcore writes none of its
/// cache. Configured offline, from the copies of the third parties this build already fetched.
// @verifies VER-00846-1
TEST(TestAsSubproject, ItLeavesTheConsumersOwnOptionsAsTheConsumerSaidThem) {
  const std::filesystem::path source(DRIFTCORE_SOURCE_DIR);
  const std::filesystem::path deps = std::filesystem::path(DRIFTCORE_BINARY_DIR) / "_deps";
  // a folder of its own per run, its log inside: no other job on the runner, nor one another user left, shares it
  // (DS-1158)
  const std::filesystem::path out =
      std::filesystem::temp_directory_path() / ("driftcore-as-subproject-" + std::to_string(std::random_device{}()));
  std::filesystem::create_directories(out);
  const std::filesystem::path build = out / "build";
  std::string command = "cmake -S \"" + (source / "tests/integration/drift/core/subproject/consumer").string() + "\" -B \"" +
                        build.string() + "\" -DDRIFTCORE_DIR=\"" + source.string() + "\"";
  for (const char* name : {"tree_sitter", "nlohmann_json", "miniz"}) {
    std::string upper(name);
    for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    command += " -DFETCHCONTENT_SOURCE_DIR_" + upper + "=\"" + (deps / (std::string(name) + "-src")).string() + "\"";
  }
  ASSERT_EQ(std::system((command + " > \"" + (out / "configure.log").string() + "\" 2>&1").c_str()), 0) << command;
  std::stringstream cache;
  {
    std::ifstream in(build / "CMakeCache.txt");  // closed before the folder is removed: Windows keeps an open file
    cache << in.rdbuf();
  }
  EXPECT_NE(cache.str().find("BUILD_TESTS:BOOL=ON"), std::string::npos);
  EXPECT_NE(cache.str().find("BUILD_SHARED_LIBS:BOOL=ON"), std::string::npos);
  for (const char* name : {"BUILD_EXAMPLES:", "BUILD_FUZZERS:", "INSTALL_PROJECT:", "CMAKE_POLICY_VERSION_MINIMUM:"})
    EXPECT_EQ(cache.str().find(name), std::string::npos) << name << " was written into the consumer's cache";
  std::error_code left;  // a folder the system still holds is left to the next run, which removes it first
  std::filesystem::remove_all(out, left);
}

}  // namespace
