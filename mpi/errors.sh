#!/bin/bash

set -e

cd "$(dirname "$0")"

mkdir -p results
echo 'N;Nx;Ny;processes;hx;hy;tau;error_c;error_l2;relative_c;relative_l2' > results/errors.csv

for Nx in 101 201 401 801; do
    for N in 10 40 160 640; do
        if (( 2500 * N < (Nx - 1) * (Nx - 1) )); then
            continue
        fi

        mpirun -np 4 ./mpi \
            --Nx "$Nx" --Ny "$Nx" --N "$N" \
            --t0 0 --t1 0.01 \
            --Lx 1 --Ly 1 --a 0.1 \
            --debug 1 --output results/errors.csv
    done
done
