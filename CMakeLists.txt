cmake_minimum_required(VERSION 3.20)
project(elevator-dispatch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(elevator_core
    src/generator.cpp
    src/brains/nearestBrain.cpp
    src/simulator.cpp
    src/metrics.cpp
    src/brains/collectiveBrain.cpp
    src/brains/lookTarget.cpp
    src/brains/etaEstimate.cpp
    src/brains/etaBrain.cpp
)

target_include_directories(elevator_core PUBLIC src)
target_compile_options(elevator_core PUBLIC
    -Wall -Wextra -Wpedantic -Wconversion
)

add_executable(simulate src/main.cpp)
target_link_libraries(simulate PRIVATE elevator_core)
add_executable(scenarios src/scenarios.cpp)
target_link_libraries(scenarios PRIVATE elevator_core)
add_executable(compare src/compare.cpp)
target_link_libraries(compare PRIVATE elevator_core)
