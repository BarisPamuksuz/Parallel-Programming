#include <iostream>
#include <random>
#include <string>
#include <functional>
#include <mpi.h>

#include "include/CS426HW3.h"

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int wrank, wsize;
    MPI_Comm_rank(MPI_COMM_WORLD, &wrank);
    MPI_Comm_size(MPI_COMM_WORLD, &wsize);
    if (argc < 2 && wrank == 0) {
        std::cout << "Usage: " << argv[0] << " <matrix_count>\n";
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    const int mat_cnt = std::stoi(argv[1]);
    if (mat_cnt / 2 < wsize && wrank == 0) {
        std::cout << "Invalid matrix count.\n";
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    std::vector<unsigned int> dims;
    dims.reserve(mat_cnt + 1);

    // all ranks generate the same dimensions as the seed is the same
    std::uniform_int_distribution dist(10, 40);
    std::mt19937 gen(std::hash<std::string>()("good luck and dont use ai"));

    for (int i = 0; i <= mat_cnt; ++i) {
        dims.push_back(dist(gen));
    }

    double start = MPI_Wtime();
    unsigned int res = wsize == 1 ? opt_matrix_chain_serial(dims) : opt_matrix_chain_parallel(dims);
    double end = MPI_Wtime();
    if (wrank == 0) {
        std::cout << "Time: " << end - start << " (s)\n";
        // make sure to test the correctness
        std::cout << "Result: " << res << "\n";
    }
    MPI_Finalize();
}
