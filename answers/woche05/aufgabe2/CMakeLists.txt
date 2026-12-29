cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(fizzbuzz_project LANGUAGES CXX)

enable_testing()

add_subdirectory(fizzbuzz)
add_subdirectory(catch)

add_executable(fizzbuzz_tests tests/catch_main.cpp tests/fizzbuzz_tests.cpp)
target_link_libraries(fizzbuzz_tests PRIVATE fizzbuzz catch)

add_test(NAME fizzbuzz_tests COMMAND fizzbuzz_tests)
