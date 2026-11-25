cmake_minimum_required(VERSION 3.20)
project(driftcore LANGUAGES C CXX)

# driftcore: the language-independent core of the drift tools, cut out of
# DriftSpec as a proof of concept (text, emit, layout, theme, render's drawing
# half, format's frame, parse). Namespace ds:: kept on purpose: the copy is
# DriftSpec's code, and every change it needed is its own commit.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(
  $<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
  $<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>)

include(FetchContent)
# The same pins as DriftSpec. FETCHCONTENT_SOURCE_DIR_<NAME> may point at an
# existing checkout to build offline.
FetchContent_Declare(
  tree_sitter
  GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter.git
  GIT_TAG v0.25.3)
FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0)
FetchContent_Declare(
  miniz
  GIT_REPOSITORY https://github.com/richgel999/miniz.git
  GIT_TAG 3.0.2)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(INSTALL_PROJECT OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(nlohmann_json googletest miniz)
FetchContent_GetProperties(tree_sitter)
if(NOT tree_sitter_POPULATED)
  FetchContent_Populate(tree_sitter)
endif()
add_library(tree_sitter_runtime STATIC ${tree_sitter_SOURCE_DIR}/lib/src/lib.c)
target_include_directories(
  tree_sitter_runtime
  PUBLIC ${tree_sitter_SOURCE_DIR}/lib/include
  PRIVATE ${tree_sitter_SOURCE_DIR}/lib/src)

# ---- the core ----------------------------------------------------------------
file(GLOB_RECURSE driftcore_SOURCES CONFIGURE_DEPENDS src/ds/*.cpp)
add_library(driftcore STATIC ${driftcore_SOURCES})
target_include_directories(driftcore PUBLIC include)
target_link_libraries(
  driftcore
  PUBLIC tree_sitter_runtime nlohmann_json::nlohmann_json
  PRIVATE miniz)

# ---- a language for the tests: DriftSpec, a fixture ----------------------------
# The core names no language: a language hands the parser its grammar, its
# extension and its field names (parse::Language). parse's tests read DriftSpec,
# so DriftSpec's half of that seam lives here as a fixture.
add_library(driftspec_language STATIC fixtures/driftspec/grammar/src/parser.c
                                       fixtures/driftspec/grammar/src/scanner.c
                                       fixtures/driftspec/src/Language.cpp)
target_include_directories(driftspec_language
                           PRIVATE fixtures/driftspec/grammar/src
                           PUBLIC fixtures/driftspec/include)
target_link_libraries(driftspec_language PUBLIC driftcore)

# ---- tests -------------------------------------------------------------------
enable_testing()
file(GLOB_RECURSE driftcore_TESTS CONFIGURE_DEPENDS "tests/*/test_*.cpp")
foreach(test_src IN LISTS driftcore_TESTS)
  get_filename_component(test_name ${test_src} NAME_WE)
  add_executable(${test_name} ${test_src})
  target_link_libraries(${test_name} PRIVATE driftcore driftspec_language
                                             GTest::gtest_main)
  target_compile_definitions(
    ${test_name}
    PRIVATE
      DRIFTSPEC_CORPUS_DIR="${CMAKE_SOURCE_DIR}/fixtures/driftspec/tests/corpus"
      DRIFTSPEC_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
