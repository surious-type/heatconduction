#!/bin/bash
#SBATCH --job-name=heat-pthread
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=36
#SBATCH --time=01:00:00
#SBATCH --output=heat-pthread-%j.log

set -e

cd "$SLURM_SUBMIT_DIR"

bash benchmark.sh
