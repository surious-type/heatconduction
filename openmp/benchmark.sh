#!/bin/bash

set -e

cd "$(dirname "$0")"

mkdir -p results
cd results

echo 'N;Nx;Ny;threads;loop;elapsed;mlups;checksum' >benchmark.csv
: >bechmark_omp_loop.csv

for config in 1000:1000 3000:500 6000:200; do
    Nx=${config%:*}
    N=${config#*:}

    for P in 1 2 4 8 16 18 36; do
        for Q in 1 2 4 8; do
            echo "Nx=$Nx N=$N threads=$P loop=$Q"
            result=$(OMP_NUM_THREADS="$P" OMP_DYNAMIC=FALSE ../heat_omp \
                --Nx "$Nx" --Ny "$Nx" --N "$N" \
                --t0 0 --t1 0.0001 \
                --Lx 1 --Ly 1 --a 0.1 \
                --loop "$Q" --debug 0) || {
                echo "$result" >&2
                exit 1
            }

            echo "$result" | awk -v N="$N" -v Nx="$Nx" -v P="$P" -v Q="$Q" '
                /^Time:/ { elapsed = $2 }
                /^MLUPS:/ { mlups = $2 }
                /^Checksum:/ { checksum = $2 }
                END {
                    if (elapsed == "" || mlups == "" || checksum == "") exit 1
                    printf "%s;%s;%s;%s;%s;%s;%s;%s\n", N, Nx, Nx, P, Q, elapsed, mlups, checksum
                }
            ' >>benchmark.csv
        done
    done
done
