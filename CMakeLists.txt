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
include(FetchContent)
FetchContent_Declare(
  tree_sitter
  GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter.git
  GIT_TAG v0.25.3
  GIT_SHALLOW TRUE)
FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  URL_HASH
    SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(
  miniz
  GIT_REPOSITORY https://github.com/richgel999/miniz.git
  GIT_TAG 3.0.2
  GIT_SHALLOW TRUE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5) # miniz still declares an old minimum
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(INSTALL_PROJECT OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(nlohmann_json miniz)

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
add_library(driftcore STATIC ${driftcore_SOURCES})
add_library(driftcore::driftcore ALIAS driftcore)
target_include_directories(driftcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(driftcore PUBLIC cxx_std_17)
target_link_libraries(
  driftcore
  PUBLIC driftcore::tree_sitter nlohmann_json::nlohmann_json
  PRIVATE miniz)
if(DRIFTCORE_WARNINGS AND NOT MSVC)
  target_compile_options(driftcore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- tests: only when asked, by default when driftcore is the top level ---------
if(DRIFTCORE_BUILD_TESTS)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
    GIT_SHALLOW TRUE)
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

  enable_testing()
  file(GLOB_RECURSE driftcore_TESTS CONFIGURE_DEPENDS
       ${CMAKE_CURRENT_SOURCE_DIR}/tests/*/test_*.cpp)
  foreach(test_src IN LISTS driftcore_TESTS)
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE driftcore driftcore_fixture_sketch
                                               GTest::gtest_main)
    target_compile_definitions(
      ${test_name}
      PRIVATE SKETCH_CORPUS_DIR="${fixture}/tests/corpus"
              DRIFTCORE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME ${test_name} COMMAND ${test_name})
  endforeach()
  # the check a consumer runs on what its design declares of driftcore (DS-656): its comparison, no ds run
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME test_check_core_surface
             COMMAND ${Python3_EXECUTABLE} -m unittest test_check_core_surface
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tools)
  endif()
endif()
