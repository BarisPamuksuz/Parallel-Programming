#!/bin/sh
#SBATCH -J "OMP_QSort"
#SBATCH -A egitimg13
#SBATCH -p orfoz
#SBATCH -o omp_%j.out
#SBATCH -e omp_%j.err
#SBATCH -N 1
#SBATCH --ntasks=1
#SBATCH --ntasks-per-node=1
#SBATCH --cpus-per-task=56
#SBATCH --time=0-0:15:00

export UCX_LOG_LEVEL=error

cd /arf/scratch/egitimg13u2/Project2

echo "===== OpenMP Quicksort Benchmark ====="

echo "--- 7 threads ---"
export OMP_NUM_THREADS=7
./build/omp_test

echo "--- 14 threads ---"
export OMP_NUM_THREADS=14
./build/omp_test

echo "--- 28 threads ---"
export OMP_NUM_THREADS=28
./build/omp_test

echo "--- 56 threads ---"
export OMP_NUM_THREADS=56
./build/omp_test
