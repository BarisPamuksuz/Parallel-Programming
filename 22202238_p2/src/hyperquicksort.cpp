#include <mpi.h>
#include <algorithm>
#include <cstring>
#include "../include/quicksort.h"

static int* sorted_merge(const int* a, int na, const int* b, int nb, int& out_size) {
    out_size = na + nb;
    int* result = new int[out_size];
    int i = 0, j = 0, k = 0;
    while (i < na && j < nb) {
        if (a[i] <= b[j])
            result[k++] = a[i++];
        else
            result[k++] = b[j++];
    }
    while (i < na) {
        result[k++] = a[i++];
    }
    while (j < nb) {
        result[k++] = b[j++];
    }
    return result;
}

void mpi_quicksort(int*& arr, int& size) {
    int rank, nprocs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);
    MPI_Comm comm = MPI_COMM_WORLD;

    // Dimension d = log2(nprocs)
    int d = 0;
    {
        int tmp = nprocs;
        while (tmp > 1) { tmp >>= 1; d++; }
    }
    // Each processor sorts its local array
#ifdef USE_OMP_SORT
    #pragma omp parallel
    {
        #pragma omp single nowait
        {
            omp_quicksort(arr, size);
        }
    }
#else
    serial_quicksort(arr, size);
#endif
    // Iterate through each dimension from d-1 down to 0
    for (int i = d - 1; i >= 0; i--) {
        int sub_rank, sub_size;
        MPI_Comm_rank(comm, &sub_rank);
        MPI_Comm_size(comm, &sub_size);

        // This processor's array's median
        int local_median = 0;
        if (size > 0) {
            local_median = arr[size / 2];
        }
        // Other processes' arrays' medians
        int* all_medians = new int[sub_size];
        MPI_Allgather(&local_median, 1, MPI_INT, all_medians, 1, MPI_INT, comm);

        // Finding median of medians
        std::sort(all_medians, all_medians + sub_size);
        int pivot = all_medians[sub_size / 2];
        delete[] all_medians;

        // Split local data into low, <= pivot, and high, > pivot
        int split = (int)(std::upper_bound(arr, arr + size, pivot) - arr);
        int low_count = split;
        int high_count = size - split;

        // to find neighbour in the ith dimension, flip only ith bit of rank and access neighbour process
        int neighbor = rank ^ (1 << i);

        int send_count, recv_count;
        int* send_buf;
        int* keep_buf;
        int keep_count;

        if ((rank >> i) & 1) {
            // Bit i is 1: keep high part, send low part, receive neighbor's high part
            send_buf = arr;               // low part
            send_count = low_count;
            keep_buf = arr + low_count;    // high part
            keep_count = high_count;
        } else {
            // Bit i is 0: keep low part, send high part, receive neighbor's low part
            send_buf = arr + low_count;    // high part
            send_count = high_count;
            keep_buf = arr;                // low part
            keep_count = low_count;
        }

        // Both parties should first obtain recv_count to determine how much data to receive
        MPI_Sendrecv(&send_count, 1, MPI_INT, neighbor, 0,
                     &recv_count, 1, MPI_INT, neighbor, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // Allocating receive buffer
        int* recv_buf = new int[recv_count];

        // Buffers are ready, proceed to exchange data
        MPI_Sendrecv(send_buf, send_count, MPI_INT, neighbor, 1,
                     recv_buf, recv_count, MPI_INT, neighbor, 1,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // Merge the kept data with received data
        int* keep_copy = new int[keep_count];
        std::memcpy(keep_copy, keep_buf, keep_count * sizeof(int));

        // Free old array
        delete[] arr;

        // Merge into new sorted array
        arr = sorted_merge(keep_copy, keep_count, recv_buf, recv_count, size);

        delete[] keep_copy;
        delete[] recv_buf;

        // Split communicator for the next iteration:
        // ranks with bit i = 0 go into one sub-cube, bit i = 1 into another
        int color = (rank >> i) & 1;
        MPI_Comm new_comm;
        MPI_Comm_split(comm, color, rank, &new_comm);
        if (comm != MPI_COMM_WORLD) {
            MPI_Comm_free(&comm);
        }
        comm = new_comm;
    }

    // Free the last communicator
    if (comm != MPI_COMM_WORLD) {
        MPI_Comm_free(&comm);
    }
}
