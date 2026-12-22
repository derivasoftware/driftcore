cmake_minimum_required(VERSION 3.21) # PROJECT_IS_TOP_LEVEL

# driftcore: the language-independent core of the drift tools, cut out of
# DriftSpec (text, emit, layout, theme, render's drawing half, format's frame,
# parse). It builds on its own and as a subproject of a tool (DriftSpec takes it
# with FetchContent): namespaced targets, DRIFTCORE_ options, no global settings,
# its tests only when it is the top-level project.
# the version is version.json's: the manifest ci-templates' version-bump and version-release read
# (VERSION_MANIFEST), the one place it is written
file(READ "${CMAKE_CURRENT_LIST_DIR}/version.json" driftcore_manifest)
string(JSON driftcore_version GET "${driftcore_manifest}" version)
project(
  driftcore
  VERSION ${driftcore_version}
  DESCRIPTION "The language-independent core of the drift tools"
  LANGUAGES C CXX)

option(DRIFTCORE_BUILD_TESTS "Build and register driftcore's tests"
       ${PROJECT_IS_TOP_LEVEL})
option(DRIFTCORE_WARNINGS "Compile driftcore's own sources with warnings"
       ${PROJECT_IS_TOP_LEVEL})

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE
      Debug
      CACHE STRING "" FORCE)
endif()

# ---- third party: the lowest layer pins them -----------------------------------
# A consumer that declares one of these before adding driftcore wins (the first
# FetchContent declaration does); otherwise it takes driftcore's pins.
# FETCHCONTENT_SOURCE_DIR_<NAME> builds from an existing checkout, offline.
# Each pinned by version and SHA-256 through cmake/fleet.cmake's third_party(), as every drift repository
# does: from the group's package registry when FLEET_REGISTRY is set (CI), else from its origin, checked
# against the same hash; never a git clone (DS-679).
include(${CMAKE_CURRENT_LIST_DIR}/cmake/fleet.cmake)
third_party(
  tree_sitter
  VERSION
  0.25.3
  ARCHIVE
  tree-sitter-0.25.3.tar.gz
  SHA256
  862fac52653bc7bc9d2cd0630483e6bdf3d02bcd23da956ca32663c4798a93e3
  ORIGIN
  https://github.com/tree-sitter/tree-sitter/archive/refs/tags/v0.25.3.tar.gz)
third_party(
  nlohmann_json
  VERSION
  3.11.3
  ARCHIVE
  json.tar.xz
  SHA256
  d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
  ORIGIN
  https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
third_party(
  miniz
  VERSION
  3.0.2
  ARCHIVE
  miniz-3.0.2.tar.gz
  SHA256
  c4b4c25a4eb81883448ff8924e6dba95c800094a198dc9ce66a292ac2ef8e018
  ORIGIN
  https://github.com/richgel999/miniz/archive/refs/tags/3.0.2.tar.gz)
# What the third parties are told is said in this function's own scope, as plain variables their option() reads
# (CMP0077), so a consumer's cache is left as the consumer wrote it (DS-841).
function(driftcore_third_parties)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5) # miniz still declares an old minimum
  set(BUILD_EXAMPLES OFF)
  set(BUILD_FUZZERS OFF)
  set(BUILD_SHARED_LIBS OFF)
  set(INSTALL_PROJECT OFF)
  FetchContent_MakeAvailable(nlohmann_json miniz)
endfunction()
driftcore_third_parties()

# the tree-sitter runtime, one target for the core and every grammar a tool
# hands it; a consumer that already defines it is reused
if(NOT TARGET driftcore_tree_sitter)
  FetchContent_GetProperties(tree_sitter)
  if(NOT tree_sitter_POPULATED)
    FetchContent_Populate(tree_sitter)
  endif()
  add_library(driftcore_tree_sitter STATIC
              ${tree_sitter_SOURCE_DIR}/lib/src/lib.c)
  target_include_directories(
    driftcore_tree_sitter
    PUBLIC ${tree_sitter_SOURCE_DIR}/lib/include
    PRIVATE ${tree_sitter_SOURCE_DIR}/lib/src)
  add_library(driftcore::tree_sitter ALIAS driftcore_tree_sitter)
endif()

# ---- the core ----------------------------------------------------------------
file(GLOB_RECURSE driftcore_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/*.cpp)
# the viewer's files ship inside the core (DS-1071): one binary and its wasm build write a page with nothing beside
# them; a tool that serves them as files reads them from DRIFTCORE_VIEWER_DIR
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedText.cmake)
driftcore_embed_viewer(driftcore_VIEWER_ASSETS)
set(DRIFTCORE_VIEWER_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/viewer
    CACHE INTERNAL "driftcore's viewer files: scene.html, walkplayer.js, walk.js, drawings.js, delta.js, deltatab.js, themes/")
# the live session's Python (DS-1071): a tool built on driftcore ships drift_core beside its own package
set(DRIFTCORE_PYTHON_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/python
    CACHE INTERNAL "driftcore's Python: drift_core/live, the live session a tool vendors into its wheel")
add_library(driftcore STATIC ${driftcore_SOURCES} ${driftcore_VIEWER_ASSETS})
add_library(driftcore::driftcore ALIAS driftcore)
target_include_directories(driftcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(driftcore PUBLIC cxx_std_17)
# exec's PoolExecutor runs a fixed pool of std::threads
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(
  driftcore
  PUBLIC driftcore::tree_sitter nlohmann_json::nlohmann_json Threads::Threads
  PRIVATE miniz)
# the memory module's builds (design/ds/memory.ds, the Owner's D1/D2/D9): checked builds abort on a misuse (on by
# default in Debug), the testing seam of BlockSource (fail the nth block, lower a limit, force a hash) for the tests,
# and a coverage build that writes the profile before a misuse aborts. PUBLIC: every user sees the same classes.
# DRIFTCORE_MEMORY_CHECKS, when set, says it for every configuration; unset, it follows the configuration being
# built, so a multi-configuration generator (Visual Studio, Xcode) checks its Debug builds too (DS-841).
option(DRIFTCORE_MEMORY_TESTING "Build drift::core::memory's test seam" OFF)
option(DRIFTCORE_MEMORY_COVERAGE "Write the coverage profile before a memory misuse aborts" OFF)
if(NOT DEFINED DRIFTCORE_MEMORY_CHECKS)
  target_compile_definitions(driftcore PUBLIC $<$<CONFIG:Debug>:DRIFT_MEMORY_CHECKS>)
elseif(DRIFTCORE_MEMORY_CHECKS)
  target_compile_definitions(driftcore PUBLIC DRIFT_MEMORY_CHECKS)
endif()
if(DRIFTCORE_MEMORY_TESTING)
  # the seam's counters are for single-threaded tests: a ThreadSanitizer build runs without it (w2:pC, #8)
  if(CMAKE_CXX_FLAGS MATCHES "sanitize=thread")
    message(FATAL_ERROR "DRIFTCORE_MEMORY_TESTING is for single-threaded tests: turn it off with -fsanitize=thread")
  endif()
  target_compile_definitions(driftcore PUBLIC DRIFT_MEMORY_TESTING)
endif()
if(DRIFTCORE_MEMORY_COVERAGE)
  target_compile_definitions(driftcore PUBLIC DRIFT_MEMORY_COVERAGE)
endif()
# a product and a sum are rounded one after the other on every processor: GCC and Clang fuse them where it can (FMA:
# arm64, and x86-64-v3, the default of Ubuntu 26.04's amd64v3 GCC), and a coordinate then differs in its last digit
# (DS-1369). MSVC does not fuse unless asked, nor can WebAssembly.
if(NOT MSVC AND NOT EMSCRIPTEN)
  target_compile_options(driftcore PRIVATE -ffp-contract=off)
endif()
# The sources are UTF-8 and so is what they write. MSVC reads and writes the
# system's code page unless told: a character it lacks came out as '?' (DS-1371).
# PUBLIC: the headers hold such texts too.
if(MSVC)
  target_compile_options(driftcore PUBLIC /utf-8)
endif()
if(DRIFTCORE_WARNINGS AND NOT MSVC)
  target_compile_options(driftcore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- placer.wasm: the core's placer for the viewer's page (DS-1349) ---------------
# Built only by Emscripten, from the placer's sources and the packing engine alone, never the other engines: a
# standalone module with no JavaScript beside it and no exceptions. The page carries the copy kept in viewer/, compiled
# into Assets like the viewer's other files, so a tool's build needs no Emscripten; CI's wasm-placer job builds it
# again and fails when the copy differs (tools/placer_wasm.sh writes it).
if(EMSCRIPTEN)
  add_executable(
    driftcore_placer
    ${CMAKE_CURRENT_SOURCE_DIR}/app/placer/main.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/viewer/PagePlacer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/scene/Placer.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/scene/StyleSheet.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/scene/Cascade.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/drift/core/layout/PackingEngine.cpp)
  target_include_directories(driftcore_placer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(driftcore_placer PRIVATE nlohmann_json::nlohmann_json)
  target_compile_features(driftcore_placer PRIVATE cxx_std_17)
  # the sources' paths left out of the module, so the copy is the same wherever it is built; built for size, with
  # link-time optimisation, so the rule language's reader and cascade fit the page's budget (DS-1336)
  target_compile_options(driftcore_placer PRIVATE -Oz -flto -DNDEBUG -fno-exceptions -ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}/=
                                                  -ffile-prefix-map=${CMAKE_BINARY_DIR}/=)
  target_link_options(driftcore_placer PRIVATE -Oz -flto -sSTANDALONE_WASM=1 --no-entry -sALLOW_MEMORY_GROWTH=1
                      -sEXPORTED_FUNCTIONS=_placer_input,_placer_load,_placer_place,_placer_result,_placer_result_size,_placer_error,_placer_error_size,_placer_looks,_placer_looks_size)
  set_target_properties(driftcore_placer PROPERTIES OUTPUT_NAME placer SUFFIX .wasm)
endif()

# ---- tests: only when asked, by default when driftcore is the top level ---------
if(DRIFTCORE_BUILD_TESTS)
  third_party(
    googletest
    VERSION
    1.14.0
    ARCHIVE
    googletest-1.14.0.tar.gz
    SHA256
    8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7
    ORIGIN
    https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  # The core names no language: a language hands the parser its grammar, its
  # extension and its field names (parse::Language), the renderer its notation
  # and the theme its palette. The tests read sketch, a language of their own
  # (DS-646), a fixture of the tests only.
  set(fixture ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sketch)
  add_library(driftcore_fixture_sketch STATIC
              ${fixture}/grammar/src/parser.c ${fixture}/src/Language.cpp
              ${fixture}/src/Palette.cpp)
  target_include_directories(
    driftcore_fixture_sketch
    PRIVATE ${fixture}/grammar/src
    PUBLIC ${fixture}/include)
  target_link_libraries(driftcore_fixture_sketch PUBLIC driftcore)
  # outline, a slice of driftspec's grammar whose recovery wraps two misspelt openers in one error, which sketch's
  # does not (DS-986)
  set(outline ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/outline)
  add_library(driftcore_fixture_outline STATIC ${outline}/grammar/src/parser.c ${outline}/src/Language.cpp)
  target_include_directories(
    driftcore_fixture_outline
    PRIVATE ${outline}/grammar/src
    PUBLIC ${outline}/include)
  target_link_libraries(driftcore_fixture_outline PUBLIC driftcore)

  enable_testing()
  # the live session's Python (DS-1071), with a tool of the tests' own: standard library only
  find_program(DRIFTCORE_PYTHON3 python3)
  if(DRIFTCORE_PYTHON3)
    add_test(
      NAME python_live
      COMMAND ${DRIFTCORE_PYTHON3} -m unittest discover -s ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/drift_core/live
    )
    add_test(
      NAME python_live_integration
      COMMAND ${DRIFTCORE_PYTHON3} -m unittest discover -s ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/drift_core/live
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  endif()
  file(GLOB_RECURSE driftcore_TESTS CONFIGURE_DEPENDS
       ${CMAKE_CURRENT_SOURCE_DIR}/tests/*/test_*.cpp)
  # one test program per folder of tests (tests/<unit|integration>/drift/core/<module>), not one per file: the
  # evidence job reads each program's coverage map once, so 20 programs record in about 60% of the time 153 took
  # (DS-876). A test file builds what it shares at its first use, never before main, so a test is not recorded as
  # reaching what only another file's tests use.
  set(driftcore_TEST_GROUPS)
  foreach(test_src IN LISTS driftcore_TESTS)
    file(RELATIVE_PATH rel ${CMAKE_CURRENT_SOURCE_DIR}/tests ${test_src})
    get_filename_component(dir ${rel} DIRECTORY)
    string(REPLACE "/drift/core" "" dir ${dir})
    string(REPLACE "/" "_" group ${dir})
    # the benchmarks count allocations and run in a plain Release build only: a program of their own
    if(test_src MATCHES "benchmarks")
      get_filename_component(group ${test_src} NAME_WE)
      string(REPLACE "test_" "" group ${group})
    endif()
    list(APPEND driftcore_TEST_GROUPS ${group})
    list(APPEND driftcore_TESTS_${group} ${test_src})
  endforeach()
  list(REMOVE_DUPLICATES driftcore_TEST_GROUPS)
  set(driftcore_TESTS)
  foreach(group IN LISTS driftcore_TEST_GROUPS)
    list(APPEND driftcore_TESTS test_${group})
  endforeach()
  # prueba's instruction counter (DDEV-1655): the costs the tests compare are counted in executed instructions, not
  # timed. prueba is the fleet's private test harness, so an outsider's build has no copy: the tests take its header
  # when this build is pointed at one (GitLab CI points it at the pinned prueba wheel, .prueba in .gitlab-ci.yml), and
  # skip naming the reason when it is not (tests/support/Budget.hpp).
  set(PRUEBA_INCLUDE_DIR
      "$ENV{PRUEBA_INCLUDE_DIR}"
      CACHE PATH "prueba's C++ include directory (<prueba>/src/prueba/include), for the counted costs")
  if(NOT PRUEBA_INCLUDE_DIR AND FETCHCONTENT_SOURCE_DIR_PRUEBA)
    set(PRUEBA_INCLUDE_DIR "${FETCHCONTENT_SOURCE_DIR_PRUEBA}/src/prueba/include")
  endif()
  if(PRUEBA_INCLUDE_DIR AND NOT EXISTS "${PRUEBA_INCLUDE_DIR}/prueba/Instructions.hpp")
    message(FATAL_ERROR "PRUEBA_INCLUDE_DIR=${PRUEBA_INCLUDE_DIR} holds no prueba/Instructions.hpp")
  endif()
  if(PRUEBA_INCLUDE_DIR)
    message(STATUS "costs: instructions counted with ${PRUEBA_INCLUDE_DIR}/prueba/Instructions.hpp")
  else()
    message(STATUS "costs: no prueba, the counted costs skip naming the reason")
  endif()
  foreach(test_src IN LISTS driftcore_TESTS)
    set(test_name ${test_src})
    string(REPLACE "test_" "" group ${test_name})
    add_executable(${test_name} ${driftcore_TESTS_${group}})
    # what the tests ask of the system, said for POSIX and for Windows (tests/support/Platform.hpp, DS-913)
    target_include_directories(${test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/support)
    # the viewer's files as the tests compare them with what is compiled in (DS-1071)
    target_compile_definitions(${test_name} PRIVATE DRIFTCORE_VIEWER_DIR="${DRIFTCORE_VIEWER_DIR}")
    if(PRUEBA_INCLUDE_DIR) # prueba's instruction counter, for the costs counted, not timed (DDEV-1655)
      target_include_directories(${test_name} SYSTEM PRIVATE ${PRUEBA_INCLUDE_DIR})
    endif()
    target_link_libraries(${test_name} PRIVATE driftcore driftcore_fixture_sketch driftcore_fixture_outline
                                               GTest::gtest_main)
    target_compile_definitions(
      ${test_name}
      PRIVATE SKETCH_CORPUS_DIR="${fixture}/tests/corpus"
              DRIFTCORE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
              DRIFTCORE_BINARY_DIR="${CMAKE_CURRENT_BINARY_DIR}")
    add_test(NAME ${test_name} COMMAND ${test_name})
    # the memory module's tests carry a label of their own, for its sanitizer, memcheck and coverage jobs; its
    # benchmarks count allocations and run in a plain Release build only
    if(test_src MATCHES "_memory$|benchmarks")
      if(test_name MATCHES "benchmarks")
        set_tests_properties(${test_name} PROPERTIES LABELS "memory;benchmark")
      else()
        set_tests_properties(${test_name} PROPERTIES LABELS "memory")
      endif()
    endif()
    # the parser's tests time two sizes against each other (CST-00841-1): run alone, so a parallel ctest on a small
    # machine does not slow one size and not the other (DS-913: 9.2x on a 3-core macOS runner, 4-5x alone)
    if(test_name STREQUAL "test_integration_parse")
      set_tests_properties(${test_name} PROPERTIES RUN_SERIAL TRUE)
    endif()
  endforeach()
  # the viewer's own code, run by node (DS-1097): the parts of viewer/ that decide, over scenes the core writes; vitest
  # comes from the package.json at the root (npm ci). No node: the test fails rather than vanish, so a runner without it
  # is noticed, as in ds. Labelled js: a build for the sanitizers leaves it out (-LE js), since node's code is not what
  # they instrument and the viewer-js job runs it with the node_modules it installs (DS-1135)
  find_program(DRIFTCORE_NODE node)
  if(DRIFTCORE_NODE)
    add_test(
      NAME viewer_js
      COMMAND ${DRIFTCORE_NODE} ${CMAKE_CURRENT_SOURCE_DIR}/node_modules/vitest/vitest.mjs run
              ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/viewer
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(viewer_js PROPERTIES ENVIRONMENT "ROOT=${CMAKE_CURRENT_SOURCE_DIR}")
  else()
    add_test(NAME viewer_js COMMAND ${CMAKE_COMMAND} -E false)
  endif()
  set_tests_properties(viewer_js PROPERTIES LABELS "js")
  # libFuzzer targets, clang only, opt-in: the memory module's property drivers (MEMORY-TEST-CATALOGUE.md §8, P2), and
  # what reads a user's file: the parser in sketch, and a render-IR document drawn (DS-805). The libraries they run are
  # instrumented too, or the fuzzer sees no path and the sanitizers no access inside them.
  option(DRIFTCORE_FUZZ "Build the libFuzzer targets of tests/fuzz" OFF)
  if(DRIFTCORE_FUZZ)
    foreach(fuzzed driftcore driftcore_fixture_sketch driftcore_tree_sitter)
      target_compile_options(${fuzzed} PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=undefined)
    endforeach()
    file(GLOB driftcore_FUZZ CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz/*/fuzz_*.cpp)
    foreach(fuzz_src IN LISTS driftcore_FUZZ)
      get_filename_component(fuzz_name ${fuzz_src} NAME_WE)
      add_executable(${fuzz_name} ${fuzz_src})
      target_link_libraries(${fuzz_name} PRIVATE driftcore driftcore_fixture_sketch)
      target_compile_options(${fuzz_name} PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined)
      target_link_options(${fuzz_name} PRIVATE -fsanitize=fuzzer,address,undefined)
      # its seed corpus replayed as a test (no fuzzing: -runs=0 runs each seed once); the CI job fuzzes from it
      get_filename_component(fuzz_dir ${fuzz_src} DIRECTORY)
      string(REPLACE "fuzz_" "" fuzz_type ${fuzz_name})
      if(IS_DIRECTORY ${fuzz_dir}/corpus/${fuzz_type})
        add_test(NAME ${fuzz_name}_corpus COMMAND ${fuzz_name} -runs=0 ${fuzz_dir}/corpus/${fuzz_type})
      endif()
    endforeach()
  endif()
  # what the core's theme writes for one of the viewer's pages (DS-1095): tools/theme.py --write rewrites the pages with
  # it; never installed
  add_executable(viewer_theme app/viewer_theme/main.cpp)
  target_link_libraries(viewer_theme PRIVATE driftcore)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    # the syntax pass CI's wasm-syntax runs (DS-1069): which files it compiles and the command, no compiler run
    add_test(NAME test_wasm_syntax
             COMMAND ${Python3_EXECUTABLE} -m unittest test_wasm_syntax
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tools)
  endif()
endif()
