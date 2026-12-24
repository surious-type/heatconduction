#!/bin/bash
set -e

mkdir -p bin

flag="-O2"
optimization="O2"
for q in 1 2 4 8; do
  g++ -std=c++17 $flag -DQ=$q \
      -pthread pthread.loop.cpp -o bin/pthread_${optimization}_${q}
done

flag="-O3"
optimization="O3"
for q in 1 2 4 8; do
  g++ -std=c++17 $flag -DQ=$q \
      -pthread pthread.loop.cpp -o bin/pthread_${optimization}_${q}
done

flag="-O3 -march=skylake-avx512"
optimization="native"
for q in 1 2 4 8; do
  g++ -std=c++17 $flag -DQ=$q \
      -pthread pthread.loop.cpp -o bin/pthread_${optimization}_${q}
done

flag="-O3 -march=skylake-avx512 -funroll-loops"
optimization="unroll"
for q in 1 2 4 8; do
  g++ -std=c++17 $flag -DQ=$q \
      -pthread pthread.loop.cpp -o bin/pthread_${optimization}_${q}
done

flag="-O3 -march=skylake-avx512 -fno-tree-vectorize"
optimization="novec"
for q in 1 2 4 8; do
  g++ -std=c++17 $flag -DQ=$q \
      -pthread pthread.loop.cpp -o bin/pthread_${optimization}_${q}
done
