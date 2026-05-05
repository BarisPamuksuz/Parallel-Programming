#!/bin/sh
#SBATCH -J "MPI_OMP_QSort"
#SBATCH -A egitimg13
#SBATCH -p orfoz
#SBATCH -o mpi_omp_%j.out
#SBATCH -e mpi_omp_%j.err
#SBATCH -N 10
#SBATCH --ntasks-per-node=28
#SBATCH --cpus-per-task=2
#SBATCH --time=0-0:15:00

export UCX_LOG_LEVEL=error
export OMP_NUM_THREADS=$SLURM_CPUS_PER_TASK
ARR_SIZE=1000000000
cd /arf/scratch/egitimg13u2/Project2

echo "===== MPI+OpenMP Quicksort (1 billion elements) ====="

echo "--- 16 ranks (32 physical cores) ---"
mpirun -np 16 ./build/mpi_omp_test $ARR_SIZE

echo "--- 32 ranks (64 physical cores) ---"
mpirun -np 32 ./build/mpi_omp_test $ARR_SIZE

echo "--- 64 ranks (128 physical cores) ---"
mpirun -np 64 ./build/mpi_omp_test $ARR_SIZE

echo "--- 128 ranks (256 physical cores) ---"
mpirun -np 128 ./build/mpi_omp_test $ARR_SIZE

echo "--- 256 ranks (512 physical cores) ---"
mpirun -np 256 ./build/mpi_omp_test $ARR_SIZE