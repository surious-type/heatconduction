#!/bin/bash

set -e

cd "$(dirname "$0")"

mkdir -p results
echo 'N;Nx;Ny;processes;elapsed;mlups' > results/benchmark.csv

for config in 1000:1000 3000:500 6000:200; do
    Nx=${config%:*}
    N=${config#*:}

    for P in 1 2 4 8 16 18 36; do
        mpirun -np "$P" ./mpi \
            --Nx "$Nx" --Ny "$Nx" --N "$N" \
            --t0 0 --t1 0.0001 \
            --Lx 1 --Ly 1 --a 0.1 \
            --debug 0 --output results/benchmark.csv
    done
done
