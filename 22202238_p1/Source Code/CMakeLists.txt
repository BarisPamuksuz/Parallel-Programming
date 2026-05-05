cmake_minimum_required(VERSION 3.14)
project(CS426HW1 CXX)
set(CMAKE_CXX_STANDARD 23)

find_package(OpenMP REQUIRED) # finds OpenMP
include(FetchContent)
FetchContent_Declare(
    googlebenchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.9.4
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

include_directories(/arf/scratch/egitimg13u2/Project1/imgDir)

add_library(CS426HW1 src/mandelbrot.cpp src/nosp.cpp)
target_link_libraries(CS426HW1 PUBLIC OpenMP::OpenMP_CXX /arf/scratch/egitimg13u2/Project1/imgDir/libsave_img.a)

link_libraries(CS426HW1 benchmark::benchmark) # linked to executables only

add_executable(test_serial test.cpp)
target_compile_definitions(test_serial PRIVATE TEST_SERIAL)
add_executable(test_parallel test.cpp)
target_compile_definitions(test_parallel PRIVATE TEST_PARALLEL)
add_executable(test_serial_mandel test.cpp)
target_compile_definitions(test_serial_mandel PRIVATE TEST_SERIAL_MANDEL)
add_executable(test_parallel_mandel test.cpp)
target_compile_definitions(test_parallel_mandel PRIVATE TEST_PARALLEL_MANDEL)
add_executable(test_correctness test_correctness.cpp)
target_link_libraries(test_correctness PRIVATE CS426HW1)
