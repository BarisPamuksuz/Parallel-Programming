#include <benchmark/benchmark.h>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <random>
#include "include/quicksort.h"

class SortingFixture : public benchmark::Fixture {
public:
    std::vector<int> original_arr;
    std::vector<int> copy_arr;

    void SetUp(const ::benchmark::State& state) override {
        size_t size = state.range(0);
        original_arr.resize(size);
        copy_arr.resize(size);

        std::mt19937 gen(42); 
        std::uniform_int_distribution<int> dist(0, INT32_MAX);
        for (size_t i = 0; i < size; ++i) {
            original_arr[i] = dist(gen);
        }
    }
};

BENCHMARK_DEFINE_F(SortingFixture, StdSort)(benchmark::State& state) {
    size_t N = state.range(0);
    state.SetComplexityN(N);
    for (auto _ : state) {
        state.PauseTiming();
        std::copy(original_arr.begin(), original_arr.end(), copy_arr.begin());
        state.ResumeTiming();

        std::sort(copy_arr.begin(), copy_arr.end());
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

BENCHMARK_DEFINE_F(SortingFixture, SerialQuicksort)(benchmark::State& state) {
    size_t N = state.range(0);
    state.SetComplexityN(N);
    for (auto _ : state) {
        state.PauseTiming();
        std::copy(original_arr.begin(), original_arr.end(), copy_arr.begin());
        state.ResumeTiming();

        serial_quicksort(copy_arr.data(), state.range(0));
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

BENCHMARK_DEFINE_F(SortingFixture, OmpQuicksort)(benchmark::State& state) {
    size_t N = state.range(0);
    state.SetComplexityN(N);
    for (auto _ : state) {
        state.PauseTiming();
        std::copy(original_arr.begin(), original_arr.end(), copy_arr.begin());
        state.ResumeTiming();

        #pragma omp parallel
        {
            #pragma omp single nowait
            {
                omp_quicksort(copy_arr.data(), state.range(0) - 1);
            }
        }
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

BENCHMARK_REGISTER_F(SortingFixture, StdSort)->RangeMultiplier(10)->Range(10000, 10000000)->UseRealTime()->Unit(benchmark::kMillisecond)->Complexity(benchmark::oAuto);
BENCHMARK_REGISTER_F(SortingFixture, SerialQuicksort)->RangeMultiplier(10)->Range(10000, 10000000)->UseRealTime()->Unit(benchmark::kMillisecond)->Complexity(benchmark::oAuto);
BENCHMARK_REGISTER_F(SortingFixture, OmpQuicksort)->RangeMultiplier(10)->Range(10000, 10000000)->UseRealTime()->Unit(benchmark::kMillisecond)->Complexity(benchmark::oAuto);

BENCHMARK_MAIN();