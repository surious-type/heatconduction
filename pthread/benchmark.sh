#!/bin/bash

set -e

cd "$(dirname "$0")"

mkdir -p results

for optimization in O2 O3 native unroll novec; do
    output="results/benchmark_${optimization}.csv"
    echo 'threads;block;elapsed;mlups;N;Nx;Ny' > "$output"

    for config in 1000:1000 3000:500 6000:200; do
        Nx=${config%:*}
        N=${config#*:}

        for block in 1 2 4 8; do
            for P in 1 2 4 8 16 18 36; do
                ../bin/pthread_${optimization}_${block} \
                    --threads "$P" \
                    --Nx "$Nx" --Ny "$Nx" --N "$N" \
                    --t0 0 --t1 0.0001 \
                    --Lx 1 --Ly 1 --a 0.1 \
                    --debug 0 --output "$output"
            done
        done
    done
done
