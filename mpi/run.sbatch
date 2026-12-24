#!/bin/bash
#SBATCH --job-name=heat-mpi
#SBATCH --nodes=1
#SBATCH --ntasks=36
#SBATCH --cpus-per-task=1
#SBATCH --time=1:00:00
#SBATCH --output=heat-mpi.log

set -e

cd "$SLURM_SUBMIT_DIR"

bash benchmark.sh
