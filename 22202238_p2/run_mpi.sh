#!/bin/sh
#SBATCH -J "MPI_QSort"
#SBATCH -A egitimg13
#SBATCH -p orfoz
#SBATCH -o mpi_%j.out
#SBATCH -e mpi_%j.err
#SBATCH -N 10
#SBATCH --ntasks-per-node=56
#SBATCH --cpus-per-task=1
#SBATCH --time=0-0:15:00

export UCX_LOG_LEVEL=error
ARR_SIZE=1000000000
cd /arf/scratch/egitimg13u2/Project2

echo "===== Pure MPI Quicksort (1 billion elements) ====="

echo "--- 32 ranks ---"
mpirun -np 32 ./build/mpi_test $ARR_SIZE

echo "--- 64 ranks ---"
mpirun -np 64 ./build/mpi_test $ARR_SIZE

echo "--- 128 ranks ---"
mpirun -np 128 ./build/mpi_test $ARR_SIZE

echo "--- 256 ranks ---"
mpirun -np 256 ./build/mpi_test $ARR_SIZE

echo "--- 512 ranks ---"
mpirun -np 512 ./build/mpi_test $ARR_SIZE