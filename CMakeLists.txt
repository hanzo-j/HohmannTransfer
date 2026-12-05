cmake_minimum_required(VERSION 3.20)

project(
    HohmannTransfer
    VERSION 0.1.0
    DESCRIPTION "Numerical Simulation of Hohmann Orbital Transfers"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(HohmannTransfer
    src/main.cpp
)

target_include_directories(HohmannTransfer PRIVATE src)

target_compile_options(HohmannTransfer PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

find_package(raylib CONFIG REQUIRED)

add_executable(HohmannVisualizer
    src/visualization/Visualizer.cpp
)

target_include_directories(HohmannVisualizer PRIVATE src)

target_link_libraries(HohmannVisualizer PRIVATE raylib)

target_compile_options(HohmannVisualizer PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Automated scientific experiments
add_executable(HohmannExperiments
    src/analysis/ExperimentRunner.cpp
)

target_include_directories(HohmannExperiments PRIVATE src)

target_compile_options(HohmannExperiments PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)