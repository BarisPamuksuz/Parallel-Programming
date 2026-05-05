#include <mpi.h>
#include <vector>
#include <algorithm>
#include <climits>
#include "../include/CS426HW3.h"

unsigned int opt_matrix_chain_serial(const std::vector<unsigned int>& dims) {
    int total_n = dims.size() - 1;
    if (total_n <= 0) return 0;

    int N = total_n + 1;
    std::vector<unsigned int> m_flat(N * N, 0);

    for (int k = 1; k < total_n; ++k) {
        for (int i = 1; i <= total_n - k; ++i) {
            int j = i + k;
            unsigned int min_cost = UINT_MAX;
            unsigned int p_i_1 = dims[i - 1];
            unsigned int p_j = dims[j];
            
            const unsigned int* row_i = &m_flat[i * N];

            for (int x = i; x < j; ++x) {
                unsigned int cost = row_i[x] + m_flat[(x + 1) * N + j] + p_i_1 * dims[x] * p_j;
                if (cost < min_cost) min_cost = cost;
            }
            m_flat[i * N + j] = min_cost;
        }
    }
    return m_flat[1 * N + total_n];
}

unsigned int opt_matrix_chain_parallel(const std::vector<unsigned int>& dims) {
    int wrank, wsize;
    MPI_Comm_rank(MPI_COMM_WORLD, &wrank);
    MPI_Comm_size(MPI_COMM_WORLD, &wsize);

    const int total_n = dims.size() - 1;
    if (total_n <= 0) return 0;
    if (total_n == 1) return 0;

    const int local_cols = total_n / wsize + (total_n % wsize > wrank);
    const int dim_offset = wrank * (total_n / wsize) + (total_n % wsize > wrank ? wrank : total_n % wsize);
    const int start_col = dim_offset + 1;
    const int end_col = dim_offset + local_cols;

    const int N = total_n + 1;
    std::vector<unsigned int> m_flat(N * N, 0);

    std::vector<std::vector<int>> all_counts(total_n, std::vector<int>(wsize));
    std::vector<std::vector<int>> all_displs(total_n, std::vector<int>(wsize));
    
    int max_send_size = 0;
    for (int k = 1; k < total_n; ++k) {
        int current_displ = 0;
        for (int r = 0; r < wsize; ++r) {
            int r_cols = total_n / wsize + (total_n % wsize > r);
            int r_offset = r * (total_n / wsize) + (total_n % wsize > r ? r : total_n % wsize);
            int r_start_col = r_offset + 1;
            int r_end_col = r_offset + r_cols;

            int r_start_j = std::max(r_start_col, k + 1);
            int r_count = std::max(0, r_end_col - r_start_j + 1);

            all_counts[k][r] = r_count;
            all_displs[k][r] = current_displ;
            current_displ += r_count;
        }
        if (all_counts[k][wrank] > max_send_size) {
            max_send_size = all_counts[k][wrank];
        }
    }

    std::vector<unsigned int> send_buf(std::max(1, max_send_size));
    std::vector<unsigned int> recv_buf(total_n); 
    std::vector<MPI_Request> reqs;
    reqs.reserve(wsize * 2);

    std::vector<unsigned int> comm_buf_recv(total_n);
    std::vector<unsigned int> comm_buf_send(total_n);
    MPI_Request recv_req = MPI_REQUEST_NULL;
    MPI_Request send_req = MPI_REQUEST_NULL;

    for (int k = 1; k < total_n; ++k) {
        int recv_count = all_displs[k][wrank]; 
        int local_count = all_counts[k][wrank];
        int send_count = recv_count + local_count;
        int start_j = std::max(start_col, k + 1);

        if (wrank > 0 && recv_count > 0) {
            MPI_Irecv(comm_buf_recv.data(), recv_count, MPI_UNSIGNED, wrank - 1, k, MPI_COMM_WORLD, &recv_req);
        }
        std::vector<unsigned int> local_data(std::max(1, local_count)); 
        for (int c = 0; c < local_count; ++c) {
            int j = start_j + c;
            int i = j - k;
            unsigned int min_cost = UINT_MAX;
            unsigned int p_i_1 = dims[i - 1];
            unsigned int p_j = dims[j];
            const unsigned int* row_i = &m_flat[i * N];

            for (int x = i; x < j; ++x) {
                unsigned int cost = row_i[x] + m_flat[(x + 1) * N + j] + p_i_1 * dims[x] * p_j;
                if (cost < min_cost) min_cost = cost;
            }
            m_flat[i * N + j] = min_cost;
            local_data[c] = min_cost;
        }

        if (wrank > 0 && recv_count > 0) {
            MPI_Wait(&recv_req, MPI_STATUS_IGNORE);
            for (int r = 0; r < wrank; ++r) {
                int r_count = all_counts[k][r];
                int r_offset = r * (total_n / wsize) + (total_n % wsize > r ? r : total_n % wsize);
                int r_start_j = std::max(r_offset + 1, k + 1);
                int displ = all_displs[k][r];
                
                for (int c = 0; c < r_count; ++c) {
                    int j = r_start_j + c;
                    int i = j - k;
                    m_flat[i * N + j] = comm_buf_recv[displ + c];
                }
            }
        }

        if (wrank < wsize - 1 && send_count > 0) {
            if (send_req != MPI_REQUEST_NULL) {
                MPI_Wait(&send_req, MPI_STATUS_IGNORE);
            }

            if (recv_count > 0) {
                std::copy(comm_buf_recv.begin(), comm_buf_recv.begin() + recv_count, comm_buf_send.begin());
            }
            if (local_count > 0) {
                std::copy(local_data.begin(), local_data.begin() + local_count, comm_buf_send.begin() + recv_count);
            }

            MPI_Isend(comm_buf_send.data(), send_count, MPI_UNSIGNED, wrank + 1, k, MPI_COMM_WORLD, &send_req);
        }
    }

    if (send_req != MPI_REQUEST_NULL) {
        MPI_Wait(&send_req, MPI_STATUS_IGNORE);
    }

    unsigned int final_ans = m_flat[1 * N + total_n];
    MPI_Bcast(&final_ans, 1, MPI_UNSIGNED, wsize - 1, MPI_COMM_WORLD);

    return final_ans;
}