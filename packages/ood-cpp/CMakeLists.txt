cmake_minimum_required(VERSION 3.16)
project(ood-cpp VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ood src/ood.cpp)
target_include_directories(ood PUBLIC include)

add_executable(ood_example examples/main.cpp)
target_link_libraries(ood_example PRIVATE ood)

enable_testing()
add_executable(ood_tests tests/test_ood.cpp)
target_link_libraries(ood_tests PRIVATE ood)
add_test(NAME ood_tests COMMAND ood_tests)
