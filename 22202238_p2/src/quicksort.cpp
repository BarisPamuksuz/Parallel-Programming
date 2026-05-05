#include <algorithm>
#include "../include/quicksort.h"

// you can implement your helper functions here
// serial and omp versions have some common stuff
// make sure to utilize that to avoid code duplication

int hoare_partition(int* arr, int size) {
    int pivot = arr[0];
    int i = -1;
    int j = size;
    while (true) {
        do {
            i++;
        } while(arr[i] < pivot);

        do {
            j--;
        } while(arr[j] > pivot);

        if (i >= j) {
            return j;
        }
        std::swap(arr[i], arr[j]);
    } 
}

void serial_quicksort(int* arr, int size) {
    if (size <= 1) {
        return;
    }
    int pivotI = hoare_partition(arr, size);
    serial_quicksort(arr, pivotI + 1);
    serial_quicksort(arr + pivotI + 1, size - pivotI - 1);
}

void omp_quicksort(int* arr, int size) {
    if (size <= 1) {
        return;
    }
    int pivotI = hoare_partition(arr, size);
    #pragma omp task shared(arr)
    omp_quicksort(arr, pivotI + 1);
    #pragma omp task shared(arr)
    omp_quicksort(arr + pivotI + 1, size - pivotI - 1);
    #pragma omp taskwait
}



