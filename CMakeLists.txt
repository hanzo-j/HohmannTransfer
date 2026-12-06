cmake_minimum_required(VERSION 3.20)

project(
    HohmannTransfer
    VERSION 1.0.0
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

option(BUILD_VISUALIZER "Build the graphical simulator" ON)

if(BUILD_VISUALIZER)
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

endif()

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

include(CTest)

if(BUILD_TESTING)
    foreach(test_name IN ITEMS PhysicsTest SimulationTest AnalysisTest)
        add_executable(${test_name} tests/${test_name}.cpp)
        target_include_directories(${test_name} PRIVATE src)
        target_compile_options(${test_name} PRIVATE -Wall -Wextra -Wpedantic)
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()
