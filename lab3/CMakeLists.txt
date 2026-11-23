cmake_minimum_required(VERSION 3.10)
project(GameDevLab3 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(gamedev INTERFACE)
target_include_directories(gamedev INTERFACE include)

add_executable(demo demo/main.cpp)
target_link_libraries(demo gamedev)

add_executable(unit_tests
    tests/test_main.cpp
    tests/test_people_assets.cpp
    tests/test_tasks_devops.cpp
    tests/test_gameplay_business.cpp)
target_link_libraries(unit_tests gamedev)

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests)
