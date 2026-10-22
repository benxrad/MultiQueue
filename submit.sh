#!/bin/bash
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4
#SBATCH --time=02:00
#SBATCH --mem=3G
#SBATCH --partition=slow


srun /home/$USER/assignments/cmpt431_A1/triangle_counting_s1.o --inputFile "testGraphConverted" --nWorkers 4 --strategy 1