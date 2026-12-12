cmake_minimum_required(VERSION 3.20)
project(sw_battle_test)

set(CMAKE_CXX_STANDARD 20)

file(GLOB_RECURSE CORE_FEATURES_SOURCES
    src/Core/*.cpp src/Core/*.hpp
    src/Features/*.cpp src/Features/*.hpp)
add_library(sw_core STATIC ${CORE_FEATURES_SOURCES})
target_include_directories(sw_core PUBLIC src/)

file(GLOB_RECURSE IO_SOURCES src/IO/*.cpp src/IO/*.hpp)
add_executable(sw_battle_test src/main.cpp src/BattleRunner.cpp src/BattleRunner.hpp ${IO_SOURCES})
target_link_libraries(sw_battle_test PRIVATE sw_core)

add_executable(sw_tests tests/Tests.cpp)
target_link_libraries(sw_tests PRIVATE sw_core)

enable_testing()
add_test(NAME sw_tests COMMAND sw_tests)
