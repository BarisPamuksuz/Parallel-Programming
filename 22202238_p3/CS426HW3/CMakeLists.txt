cmake_minimum_required(VERSION 3.14)
project(CS426HW3)
set(CMAKE_CXX_STANDARD 23)
find_package(MPI REQUIRED)
add_library(CS426HW3 src/matrix_chain.cpp)
target_link_libraries(CS426HW3 PUBLIC MPI::MPI_CXX)
link_libraries(CS426HW3)
add_executable(benchmark main.cpp)

