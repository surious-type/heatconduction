#!/bin/bash
#SBATCH --job-name=heat-omp
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=36
#SBATCH --time=01:00:00
#SBATCH --output=heat-omp.log

export OMP_PLACES=cores
export OMP_PROC_BIND=spread

set -e

cd "$SLURM_SUBMIT_DIR"

bash benchmark.sh
