#!/bin/sh
#SBATCH -J "HW3"            # name of the job
#SBATCH -A egitimg13        # account
#SBATCH -p orfoz            # partition (DO NOT CHANGE) (eating's forbidden)
#SBATCH -o slo%j            # output file
#SBATCH -e sle%j            # error output file
#SBATCH -N 2                # number of nodes
#SBATCH --ntasks-per-node=112 # number of tasks per node
#SBATCH --time=0-0:10:00    # maximum run time (D-HH:MM:SS)

# !! THIS ONE REQUESTS TWO NODES !!

# assuming you're running this from the scripts folder
EXECUTABLE="../build/benchmark"

for cores in 168 224
do
   echo "Cores: $cores"
   mpirun -np $cores $EXECUTABLE 4000
done
