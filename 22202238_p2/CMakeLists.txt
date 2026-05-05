cmake_minimum_required(VERSION 3.14)
project(CS426HW2 CXX)
set(CMAKE_CXX_STANDARD 23)

set(MPI_CXX_COMPILER "/arf/sw/lib/openmpi/5.0.4/bin/mpicxx" CACHE PATH "TRUBA MPI")
find_package(OpenMP REQUIRED)
find_package(MPI REQUIRED)
include(FetchContent)
FetchContent_Declare(
    googlebenchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.9.4
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

# Base library: serial + omp quicksort only
add_library(CS426HW2_base src/quicksort.cpp)
target_include_directories(CS426HW2_base PUBLIC include)
target_link_libraries(CS426HW2_base PUBLIC OpenMP::OpenMP_CXX MPI::MPI_CXX)

# OMP benchmark (Google Benchmark)
add_executable(omp_test omp_benchmark.cpp)
target_link_libraries(omp_test PRIVATE CS426HW2_base benchmark::benchmark)
target_compile_definitions(omp_test PRIVATE OMP_TEST)

# Pure MPI benchmark (serial quicksort inside MPI)
add_executable(mpi_test mpi_benchmark.cpp src/hyperquicksort.cpp)
target_link_libraries(mpi_test PRIVATE CS426HW2_base)
target_compile_definitions(mpi_test PRIVATE MPI_TEST)

# MPI+OpenMP benchmark (omp quicksort inside MPI)
add_executable(mpi_omp_test mpi_benchmark.cpp src/hyperquicksort.cpp)
target_link_libraries(mpi_omp_test PRIVATE CS426HW2_base)
target_compile_definitions(mpi_omp_test PRIVATE MPI_TEST USE_OMP_SORT)