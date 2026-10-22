#!/bin/bash
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4
#SBATCH --time=02:00
#SBATCH --mem=4G
#SBATCH --partition=slow

echo ==============================
echo         RUNNING S1 ON LJ GRAPH       
echo .
srun /home/$USER/assignments/cmpt431_A2/build/triangle_counting_s1.o --inputFile "/scratch/input_graphs/lj" --nWorkers 4 --strategy 1


echo ==============================
echo       RUNNING S1 ON TEST GRAPH       
echo .
srun /home/$USER/assignments/cmpt431_A2/build/triangle_counting_s1.o --inputFile "/scratch/input_graphs/test_25M_50M" --nWorkers 4 --strategy 1
