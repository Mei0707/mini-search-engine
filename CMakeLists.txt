cmake_minimum_required(VERSION 3.16)
project(MiniSearchEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific optimization flags
set(RELEASE_OPT_FLAGS "-O3 -DNDEBUG")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  set(RELEASE_OPT_FLAGS "${RELEASE_OPT_FLAGS} -march=native")
endif()

# Build types
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fsanitize=address,undefined")
set(CMAKE_CXX_FLAGS_RELEASE "${RELEASE_OPT_FLAGS}")

# Optional: find libcurl for GPT-4 API integration
find_package(CURL QUIET)

# ─── Core library ────────────────────────────────────────────────────────────
file(GLOB_RECURSE CORE_SOURCES "src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(search_core STATIC ${CORE_SOURCES})
target_include_directories(search_core PUBLIC include)

if(CURL_FOUND)
  target_link_libraries(search_core PUBLIC CURL::libcurl)
  target_compile_definitions(search_core PUBLIC HAVE_CURL)
  message(STATUS "libcurl found — GPT-4 query rewriting enabled")
else()
  message(STATUS "libcurl NOT found — GPT-4 query rewriting will be disabled at runtime")
endif()

# ─── Main executable ─────────────────────────────────────────────────────────
add_executable(search_engine src/main.cpp)
target_link_libraries(search_engine PRIVATE search_core)

# ─── Tests ───────────────────────────────────────────────────────────────────
enable_testing()

foreach(test_src IN ITEMS
    tests/test_trie.cpp
    tests/test_posting_list.cpp
    tests/test_bm25.cpp
    tests/test_tokenizer.cpp
    tests/test_query_processor.cpp
    tests/test_dynamic_array.cpp)
  get_filename_component(test_name ${test_src} NAME_WE)
  add_executable(${test_name} ${test_src})
  target_link_libraries(${test_name} PRIVATE search_core)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

add_test(
  NAME test_integration
  COMMAND bash
          ${CMAKE_SOURCE_DIR}/tests/test_integration.sh
          $<TARGET_FILE:search_engine>
          ${CMAKE_SOURCE_DIR}/tests/fixtures/integration_corpus.tsv
)

# ─── Benchmark ───────────────────────────────────────────────────────────────
add_executable(benchmark benchmark/bench_main.cpp)
target_link_libraries(benchmark PRIVATE search_core)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
