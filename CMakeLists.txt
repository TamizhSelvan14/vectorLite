cmake_minimum_required(VERSION 3.14)
project(VectorLite CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable compiler warnings for systems programming safety
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror -O3)
endif()

# Fetch dependencies
include(FetchContent)

# 1. nlohmann/json
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

# 2. GoogleTest
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
)
# Prevent overriding parent compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Library targets
add_library(vectorlite_lib
    src/vector_store.cpp
    src/similarity.cpp
    src/metadata_filter.cpp
    src/search_engine.cpp
    src/persistence.cpp
    src/benchmark.cpp
)

target_include_directories(vectorlite_lib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(vectorlite_lib PRIVATE nlohmann_json)

# CLI Binary
add_executable(vectorlite src/main.cpp)
target_link_libraries(vectorlite PRIVATE vectorlite_lib nlohmann_json)

# Test Binary
enable_testing()
add_executable(vectorlite_tests
    tests/test_similarity.cpp
    tests/test_search_engine.cpp
    tests/test_metadata_filter.cpp
    tests/test_persistence.cpp
)
target_link_libraries(vectorlite_tests PRIVATE
    vectorlite_lib
    gtest_main
    nlohmann_json
)

# Discover GTest tests
include(GoogleTest)
gtest_discover_tests(vectorlite_tests)
