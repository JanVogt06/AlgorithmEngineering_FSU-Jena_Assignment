cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(quantize LANGUAGES C)

find_package(OpenMP REQUIRED)

add_library(quantize STATIC
        include/libimagequant.h
        src/blur.c src/blur.h
        src/kmeans.c src/kmeans.h
        src/libimagequant.c
        src/mediancut.c src/mediancut.h
        src/mempool.c src/mempool.h
        src/nearest.c src/nearest.h
        src/pam.c src/pam.h
)
# only libimagequant.h is needed from outside, the other headers stay in src
target_include_directories(quantize PUBLIC include)
target_compile_features(quantize PRIVATE c_std_99)
target_link_libraries(quantize PRIVATE OpenMP::OpenMP_C)
