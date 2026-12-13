cmake_minimum_required(VERSION 3.22)
project(CubeScramblerTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(MAIN_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../main/cpp")

add_executable(cubescrambler_tests
        ScramblerAndMathTest.cpp
        "${MAIN_CPP_DIR}/Scrambler.cpp"
)

target_include_directories(cubescrambler_tests PRIVATE "${MAIN_CPP_DIR}")
target_link_libraries(cubescrambler_tests PRIVATE GTest::gtest_main)

enable_testing()
include(GoogleTest)
gtest_discover_tests(cubescrambler_tests)