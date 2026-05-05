#ifndef QUICKSORT_H
#define QUICKSORT_H

void serial_quicksort(int* arr, int size);

void omp_quicksort(int* arr, int size);

/**
 * Ranks sort the whole array by exchanging their either upper or lower parts.
 * In the end, each rank will have some part of the whole array in sorted order.
 * Perform "the gathering at rank 0" in mpi_benchmark.cpp after calling this function.
 */
void mpi_quicksort(int*& arr, int& size);

#endif //QUICKSORT_H
