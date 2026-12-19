cmake_minimum_required(VERSION 3.21)
project(TwoSum_Algorithm_Analyzer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Benchmarks are only meaningful with optimisation: default to Release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(TWOSUM_BUILD_GUI "Build the Qt 6 desktop application" ON)
option(TWOSUM_BUILD_TESTS "Build the unit tests" ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Core library: algorithms, data, benchmark engine, tests, CSV (no Qt)
# ---------------------------------------------------------------------------
add_library(twosum_core STATIC
    src/algorithms/TwoSum.cpp
    src/algorithms/TwoSumTrace.cpp
    src/data/DatasetGenerator.cpp
    src/data/InputParser.cpp
    src/benchmark/Benchmark.cpp
    src/benchmark/TimeFormat.cpp
    src/testing/TestSuite.cpp
    src/exporters/CsvExporter.cpp
)
target_include_directories(twosum_core PUBLIC include)
# No link-time optimisation: the algorithms must stay opaque to the benchmark loop.
set_target_properties(twosum_core PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)

enable_testing()

if(TWOSUM_BUILD_TESTS)
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE twosum_core)
    add_test(NAME core_unit_tests COMMAND test_core)
endif()

if(TWOSUM_BUILD_GUI)
    include(cmake/Gui.cmake)
endif()
