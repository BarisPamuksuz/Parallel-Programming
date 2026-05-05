#include <algorithm>
#include <random>
#include <vector>
#include <omp.h>
#include <fstream>
#include <benchmark/benchmark.h>

#include "include/CS426HW1.h"

#if defined(TEST_SERIAL) && defined(TEST_PARALLEL)
#warning  You have activated both NOSP benchmark options!
#endif

#if defined(TEST_SERIAL_MANDEL) && defined(TEST_PARALLEL_MANDEL)
#warning  You have activated both Mandelbrot benchmark options!
#endif

#if !defined(TEST_SERIAL) && !defined(TEST_PARALLEL) && !defined(TEST_SERIAL_MANDEL) && !defined(TEST_PARALLEL_MANDEL)
#error "No benchmark mode selected!"
#endif

// ----------- NUMBER OF SHORTEST PATHS TEST PART -----------

// graph generation parameters
const static std::vector<int64_t> GRAPH_SIZES = benchmark::CreateRange(1 << 15, 1 << 26, 4);
const static std::vector<int64_t> GRAPH_SEEDS = {42, 124};


template <auto F>
static void testNosp(benchmark::State& state) {
    const int vertex_cnt = state.range(0);
    const int seed = state.range(1);


    std::vector<std::vector<int>> adj(vertex_cnt);
#pragma omp parallel
    {
        int thread_id = omp_get_thread_num();

        std::mt19937 local_gen(seed + thread_id);
        std::uniform_int_distribution degree_dist(5, 60);
        std::uniform_int_distribution edge_dist(0, vertex_cnt - 1);

#pragma omp for schedule(static)
        for (int i = 0; i < vertex_cnt; i++) {
            int degree = degree_dist(local_gen);
            adj[i].resize(degree);

            for (int j = 0; j < degree; j++) {
                int neighbor = edge_dist(local_gen);
                adj[i][j] = neighbor;
            }
        }
    }
    // remove duplicates
#pragma omp parallel for schedule(dynamic, 32)
    for (int i = 0; i < vertex_cnt; ++i) {
        std::ranges::sort(adj[i]);
        auto last = std::ranges::unique(adj[i]).begin();
        adj[i].erase(last, adj[i].end());
    }

    // run benchmark
    for (auto _ : state) {
        benchmark::DoNotOptimize(F(adj));
    }
}

#ifdef TEST_SERIAL
BENCHMARK(testNosp<nosp_serial>)->Unit(benchmark::kMillisecond)->ArgsProduct({GRAPH_SIZES,GRAPH_SEEDS});
#endif

#ifdef TEST_PARALLEL
BENCHMARK(testNosp<nosp_parallel>)->Unit(benchmark::kMillisecond)->ArgsProduct({GRAPH_SIZES,GRAPH_SEEDS});
#endif

// ----------- MANDELBROT TEST PART -----------

const static std::vector<int64_t> MANDELBROT_DIMS_SERIAL = {1024, 2048, 4096};
const static std::vector<int64_t> MANDELBROT_DIMS_PARALLEL = {1024, 2048, 4096, 8192, 16384, 32768}; 

// 1 for Static, 2 for Dynamic
const static std::vector<int64_t> SCHEDULE_TYPES = {1, 2}; 

// Chunk Strategies: 
// 0: size 1 | 1: size 'dim' (1 row) | 2: size '(dim / 64) * dim' (1 maassive block per core)
const static std::vector<int64_t> CHUNK_STRATEGIES = {0, 1, 2};

template <auto F>
static void testMandelbrot(benchmark::State& state){
    // Extract parameters
    const int dim = state.range(0);
    const int sched_type = state.range(1);
    const int chunk_strat = state.range(2);

    // Map schedule type
    omp_sched_t omp_sched = (sched_type == 1) ? omp_sched_static : omp_sched_dynamic;
    
    // Calculate chunk size dynamically based on the current dimension
    long long chunk_size = 1;

    if (chunk_strat == 0) {
        chunk_size = 128;
    } else if (chunk_strat == 1) {
        chunk_size = dim; // Exactly 1 row of pixels
    } else if (chunk_strat == 2) {
        chunk_size = (dim / 64) * dim; 
    }

    omp_set_schedule(omp_sched, chunk_size);

    const double zoom = 1.0;
    const double offsetX = 0.0;
    const double offsetY = 0.0;
    const bool save_img = false; 

    for (auto _ : state) {
        F(dim, zoom, offsetX, offsetY, save_img);
        benchmark::ClobberMemory();
    }
}

#ifdef TEST_SERIAL_MANDEL
BENCHMARK(testMandelbrot<mandelbrot_serial>)
    ->Unit(benchmark::kMillisecond)
    ->ArgsProduct({MANDELBROT_DIMS_SERIAL, {1}, {0}}); // Since serial, dummy chunk size and scheduling type param passed.
#endif

#ifdef TEST_PARALLEL_MANDEL
BENCHMARK(testMandelbrot<mandelbrot_parallel>)
    ->Unit(benchmark::kMillisecond)
    ->ArgsProduct({MANDELBROT_DIMS_PARALLEL, SCHEDULE_TYPES, CHUNK_STRATEGIES})
    ->UseRealTime(); 
#endif
BENCHMARK_MAIN();
