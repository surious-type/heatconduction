#!/bin/bash

set -e

cd "$(dirname "$0")"

mkdir -p results
cd results

echo 'N;Nx;Ny;threads;hx;hy;tau;error_c;error_l2' >errors.csv

P=4

for Nx in 101 201 401 801; do
    for N in 10 40 160 640; do
        if ((2500 * N < (Nx - 1) * (Nx - 1))); then
            continue
        fi

        echo "Nx=$Nx N=$N threads=$P"
        result=$(OMP_NUM_THREADS="$P" OMP_DYNAMIC=FALSE ../heat_omp \
            --Nx "$Nx" --Ny "$Nx" --N "$N" \
            --t0 0 --t1 0.01 \
            --Lx 1 --Ly 1 --a 0.1 \
            --debug 1) || {
            echo "$result" >&2
            exit 1
        }

        echo "$result" | awk -v N="$N" -v Nx="$Nx" -v P="$P" '
            /^C-норма:/ { c = $2 }
            /^l2-норма:/ { l2 = $2 }
            END {
                if (c == "" || l2 == "") exit 1
                printf "%s;%s;%s;%s;%.9g;%.9g;%.9g;%s;%s\n", N, Nx, Nx, P, 1/(Nx-1), 1/(Nx-1), 0.01/N, c, l2
            }
        ' >>errors.csv
    done
done
