#!/usr/bin/env bash

set -e

make

echo "Matrix Multiplication"
./matrixSeq
for processes in 1 2 4 6; do
    mpirun --oversubscribe -np "$processes" ./matrixMPI
done

echo
echo "Sieve of Eratosthenes"
./prime
for processes in 1 2 4 6; do
    mpirun --oversubscribe -np "$processes" ./primeMPI
done

echo
echo "Trapezoidal Integration"
./numIntegrate
for processes in 1 2 4 6; do
    mpirun --oversubscribe -np "$processes" ./numIntegrateMPI
done
