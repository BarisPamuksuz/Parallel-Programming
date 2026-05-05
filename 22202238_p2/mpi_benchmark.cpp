#include <iostream>
#include <mpi.h>
#include <random>
#include "include/quicksort.h"

constexpr int SEED = 42;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <array_size>\n";
        return 1;
    }
    int arr_size = std::stoi(argv[1]);

    MPI_Init(&argc, &argv);
    int wrank, wsize;
    MPI_Comm_rank(MPI_COMM_WORLD, &wrank);
    MPI_Comm_size(MPI_COMM_WORLD, &wsize);

    // "if wrank == 0" is the mpi equivalent of #pragma omp master
    if (arr_size < wsize && wrank == 0) {
        std::cout << "Invalid array size.\n";
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    int lcl_arr_size = arr_size / wsize + (arr_size % wsize > wrank);
    int* lcl_arr = new int[lcl_arr_size];
    std::uniform_int_distribution dist(0, INT32_MAX);
    // generated array is different for each # ranks, but it shouldn't matter too much for your scaling tests
    std::mt19937 gen(SEED + wrank);
    for (int i = 0; i < lcl_arr_size; i++) {
        lcl_arr[i] = dist(gen);
    }

    // Benchmark mpi_quicksort
    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();

    mpi_quicksort(lcl_arr, lcl_arr_size);

    MPI_Barrier(MPI_COMM_WORLD);
    double t_end = MPI_Wtime();
    double elapsed = t_end - t_start;

    // Gather sorted sub-arrays at rank 0
    // First gather the sizes from all ranks
    int* recv_counts = nullptr;
    int* displs = nullptr;
    if (wrank == 0) {
        recv_counts = new int[wsize];
        displs = new int[wsize];
    }
    MPI_Gather(&lcl_arr_size, 1, MPI_INT, recv_counts, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int* sorted_arr = nullptr;
    if (wrank == 0) {
        displs[0] = 0;
        for (int i = 1; i < wsize; i++) {
            displs[i] = displs[i - 1] + recv_counts[i - 1];
        }
        int total = displs[wsize - 1] + recv_counts[wsize - 1];
        sorted_arr = new int[total];
    }

    MPI_Gatherv(lcl_arr, lcl_arr_size, MPI_INT,
                sorted_arr, recv_counts, displs, MPI_INT,
                0, MPI_COMM_WORLD);

    if (wrank == 0) {
        // Verify correctness
        bool sorted = true;
        int total = displs[wsize - 1] + recv_counts[wsize - 1];
        for (int i = 1; i < total; i++) {
            if (sorted_arr[i] < sorted_arr[i - 1]) {
                sorted = false;
                break;
            }
        }
        std::cout << "Array size: " << arr_size << "\n";
        std::cout << "Processes: " << wsize << "\n";
        std::cout << "Time: " << elapsed << " seconds\n";
        std::cout << "Sorted: " << (sorted ? "YES" : "NO") << "\n";

        delete[] sorted_arr;
        delete[] recv_counts;
        delete[] displs;
    }

    delete[] lcl_arr;
    MPI_Finalize();
    return 0;
}