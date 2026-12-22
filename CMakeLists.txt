cmake_minimum_required(VERSION 3.16)
project(search_engine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
include(CTest)
find_package(Threads REQUIRED)

FetchContent_Declare(nlohmann_json
    URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.12.0
    URL_HASH SHA256=4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(search_core
    src/ConverterJSON.cpp
    src/InvertedIndex.cpp
    src/SearchServer.cpp
)
target_include_directories(search_core PUBLIC include)
target_link_libraries(search_core PUBLIC nlohmann_json::nlohmann_json Threads::Threads)

add_executable(search_engine main.cpp)
target_link_libraries(search_engine PRIVATE search_core)

if(NOT CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
    file(GLOB documents RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS "resources/*.txt")
    foreach(input_file config.json requests.json ${documents})
        configure_file("${input_file}" "${input_file}" COPYONLY)
    endforeach()
endif()

if(BUILD_TESTING)
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(search_tests tests/search_tests.cpp)
    target_link_libraries(search_tests PRIVATE search_core GTest::gtest_main)
    include(GoogleTest)
    gtest_add_tests(TARGET search_tests)
endif()
