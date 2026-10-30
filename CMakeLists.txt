cmake_minimum_required(VERSION 3.15)
project(DuckyDuck CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GTest REQUIRED)
find_package(Boost REQUIRED)
find_package(nlohmann_json REQUIRED)

# Everything in src/ except main.cpp, compiled once and shared by every program.
file(GLOB SRC_FILES CONFIGURE_DEPENDS "src/*.cpp")
list(REMOVE_ITEM SRC_FILES "${CMAKE_SOURCE_DIR}/src/main.cpp")
add_library(${PROJECT_NAME}_lib STATIC ${SRC_FILES})
target_link_libraries(${PROJECT_NAME}_lib PUBLIC boost::boost nlohmann_json::nlohmann_json)
if(NOT MSVC)
    target_compile_options(${PROJECT_NAME}_lib PUBLIC -Wall -Wextra)
endif()

function(add_program name source)
    add_executable(${PROJECT_NAME}_${name} ${source})
    target_link_libraries(${PROJECT_NAME}_${name} PRIVATE ${PROJECT_NAME}_lib)
endfunction()

add_program(main src/main.cpp)
add_program(sandbox sandbox/sandbox_main.cpp)

# Simulations of different kinds of graphs:
add_program(study_simple_graphs sandbox/study_simple_graphs.cpp)
add_program(iteration_simple_graph sandbox/iteration_simple_graph.cpp)
add_program(compare_structures sandbox/compare_structures.cpp)
# Records one simulation for viewer/index.html.
add_program(record_simulation sandbox/record_simulation.cpp)

enable_testing()
file(GLOB TEST_FILES CONFIGURE_DEPENDS "tests/*.cpp")
add_executable(${PROJECT_NAME}_unit_tests ${TEST_FILES})
target_link_libraries(${PROJECT_NAME}_unit_tests PRIVATE ${PROJECT_NAME}_lib gtest::gtest)
include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME}_unit_tests)
