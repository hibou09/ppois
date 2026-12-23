cmake_minimum_required(VERSION 3.14)
project(lab4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(lab4_cli STATIC src/cli.cpp)
target_include_directories(lab4_cli PUBLIC include)
if(NOT MSVC)
  target_compile_options(lab4_cli PRIVATE -Wall -Wextra -pedantic)
endif()

add_executable(lab4 src/main.cpp)
target_link_libraries(lab4 PRIVATE lab4_cli)

enable_testing()
add_executable(lab4_tests
  tests/test_main.cpp tests/test_sorting.cpp tests/test_graph.cpp tests/test_cli.cpp)
target_include_directories(lab4_tests PRIVATE tests)
target_link_libraries(lab4_tests PRIVATE lab4_cli)
add_test(NAME lab4_tests COMMAND lab4_tests)
