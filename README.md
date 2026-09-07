# A1 - Sequential Programs

This assignment implements and benchmarks several single-threaded C algorithms. Each program uses `clock_gettime(CLOCK_MONOTONIC, ...)` to measure the computational kernel. These implementations provide a baseline for evaluating algorithmic behavior and for later comparison with parallel versions.

## Programs

| Program | Sequential technique | Complexity / behavior |
|---|---|---|
| `arraysum.c` | Linear traversal and accumulation of 10,000 integers | **O(n)** time, **O(1)** extra space |
| `numIntegrate.c` | Trapezoidal numerical integration of `4/(1+x^2)` on `[0,1]` using 100,000 intervals | **O(n)** time, approximates pi |
| `matrixMul/` | Standard row-by-column matrix multiplication using three nested loops | **O(n^3)** time, **O(n^2)** matrix storage |
| `Nqueens/` | Recursive backtracking with row and diagonal conflict checks | Exponential search in the worst case |
| `sorts/` | Merge Sort and Bubble Sort applied to identical input data | Merge: **O(n log n)**; Bubble: **O(n^2)** |

## Build and Run

From the project root on a POSIX/Linux system:

```bash
gcc arraysum.c -o arraysum
gcc numIntegrate.c -o numIntegrate
gcc matrixMul/mainM.c -o matrixMul/matrixMul
gcc Nqueens/mainQ.c -o Nqueens/nqueens
gcc sorts/mainSorts.c -o sorts/sorts
```

Run each executable directly, for example:

```bash
./arraysum
./numIntegrate
./matrixMul/matrixMul
./Nqueens/nqueens
./sorts/sorts
```

## Correctness Checks

The implementations include deterministic or easily verified outputs:

- **Array Sum:** integers `1..10000` produce `50,005,000`.
- **Numerical Integration:** produces approximately `3.141593` for pi.
- **Matrix Multiplication:** the source contains a deterministic 3x3 test case with the expected product documented; the benchmark configuration uses 1000x1000 all-one matrices.
- **N-Queens:** the 8-queen solver uses `board[col] = row`; the recorded solution `0 4 7 5 2 6 1 3` has no row or diagonal conflicts.
- **Sorting:** both algorithms receive copies of the same random array, allowing their sorted results and runtimes to be compared directly.

## Recorded Sequential Timings

The supplied benchmark screenshot recorded:

| Operation | Time (seconds) |
|---|---:|
| Array Sum | 0.000047 |
| Numerical Integration (pi) | 0.000384 |
| Matrix Multiplication | 4.735986 |
| N-Queens | 0.000034 |
| Merge Sort | 0.000007 |
| Bubble Sort | 0.000006 |

These values are machine- and run-dependent. The matrix multiplication takes substantially longer because its work grows cubically with matrix dimension. The sorting test uses only 30 elements, so its microsecond-scale timings are too small to demonstrate asymptotic performance reliably; larger input sizes and repeated trials would give a more meaningful Merge Sort vs. Bubble Sort comparison.