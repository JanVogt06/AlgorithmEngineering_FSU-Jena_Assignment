cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(quantpng LANGUAGES C CXX)

# optimize by default, the Makefile did this too
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()

add_subdirectory(lodepng)
add_subdirectory(quantize)

add_executable(quantpng src/main.cpp)
target_link_libraries(quantpng PRIVATE lodepng quantize)
