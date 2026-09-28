# Assignment 2 - Part 2: Multithreading with pthreads

This assignment explores **multithreading with POSIX threads (`pthreads`)** by converting two sequential programs into parallel versions:

1. Array summation
2. Matrix multiplication

The assignment also benchmarks the sequential and threaded implementations using 1, 2, 3, and 4 threads and discusses synchronization requirements.

---

## Files

- `arraysum.c` - Sequential array summation
- `sumT.c` - Parallel array summation using pthreads
- `mainM.c` - Sequential matrix multiplication
- `matrixMul.h` - Sequential matrix multiplication functions and constants
- `matrixT.c` - Parallel matrix multiplication using pthreads
- `matrixT.h` - Threaded matrix multiplication declarations, shared matrices, and thread data

---

## Coding Task 1: Parallel Array Sum

The array sum program calculates the sum of the first **100,000,000 natural numbers**.

The sequential version processes the entire array with one loop. The threaded version divides the array into approximately equal contiguous sections. Each thread calculates the sum of its assigned section and stores its result in a separate element of `partialSums`.

The work is divided using:

```c
int begin = thread_id * SIZE / NUM_THREADS;
int finish = (thread_id + 1) * SIZE / NUM_THREADS;
```

Each thread first accumulates its result into a local variable and writes to `partialSums` only once after completing its section.

Expected result:

```text
5000000050000000
```

### Compile and Run

Sequential:

```bash
gcc arraysum.c -o arraysum
./arraysum
```

Parallel:

```bash
gcc -pthread sumT.c -o sumT
./sumT
```

Change `NUM_THREADS` in `sumT.c` to `1`, `2`, `3`, or `4` when benchmarking.

---

## Coding Task 2: Parallel Matrix Multiplication

The matrix multiplication problem uses matrices of size **1000 x 1000**.

The sequential implementation computes all rows of the result matrix in one thread. The parallel implementation divides the rows of the result matrix among multiple threads.

Each thread receives a different row range:

```c
int start_row = thread_id * N / NUM_THREADS;
int end_row = (thread_id + 1) * N / NUM_THREADS;
```

All threads read from the shared input matrices `A` and `B`, but each thread writes to a different set of rows in the result matrix `C`.

### Compile and Run

Sequential:

```bash
gcc mainM.c -o mainM
./mainM
```

Parallel:

```bash
gcc -pthread matrixT.c -o matrixT
./matrixT
```

Change `NUM_THREADS` in `matrixT.h` to `1`, `2`, `3`, or `4` when benchmarking.

---

## Task 3: Benchmark Results

Each configuration was run three times, and the average execution time was used.

### Array Sum Problem

Array size: **100,000,000**

| Program | Sequential | 1 Thread | 2 Threads | 3 Threads | 4 Threads |
|---|---:|---:|---:|---:|---:|
| Average Time | 0.354345 s | 0.330671 s | 0.164588 s | 0.112120 s | 0.086978 s |

The array sum showed strong scaling as the number of threads increased. The four-thread version was the fastest, completing in approximately one quarter of the sequential execution time.

### Matrix Multiplication Problem

Matrix size: **1000 x 1000**

| Program | Sequential | 1 Thread | 2 Threads | 3 Threads | 4 Threads |
|---|---:|---:|---:|---:|---:|
| Average Time | 8.114005 s | 8.586748 s | 4.094006 s | 3.399305 s | 3.113834 s |

The one-thread pthread version was slightly slower than the sequential version because it performed nearly the same computation while also introducing thread creation and joining overhead. Performance improved substantially with two or more threads, although the speedup was not perfectly proportional to the number of threads.

---

## Task 4: Observations and Synchronization

The benchmark results show that multithreading can significantly reduce execution time when a problem can be divided into independent portions. The array sum scaled particularly well from one to four threads. Matrix multiplication also improved as more threads were added, but the improvement was smaller because the threads compete for shared hardware resources such as cache and memory bandwidth.

The implementations did **not require mutual-exclusion primitives such as mutexes or semaphores** for correctness because the worker threads do not perform conflicting writes to the same memory locations.

In the array sum program, all threads read from the shared array, but each thread performs its accumulation in a local variable and writes its final result to a unique element of `partialSums`. No two threads modify the same partial sum.

In the matrix multiplication program, all threads read from matrices `A` and `B`, but each thread is responsible for a different range of rows in matrix `C`. Because the write regions do not overlap, the threads do not race to modify the same elements.

The programs do use `pthread_join()` as a synchronization mechanism. The main thread waits for all worker threads to complete before combining the partial sums or continuing after the matrix multiplication.

### Why the Manual Lock Example Is Unsafe

A manual lock such as:

```c
if (lock == 0) {
    lock = 1;

    // critical section

    lock = 0;
}
```

does not safely provide mutual exclusion because checking `lock` and setting it to `1` are separate operations.

Two threads could both observe `lock == 0` before either one changes the value. Both threads could then set `lock = 1` and enter the critical section at the same time. This creates a race condition.

A correct lock must use an atomic operation or a synchronization primitive such as `pthread_mutex_t`, which guarantees that only one thread can acquire the lock at a time.

---

## Key Concepts Demonstrated

- POSIX threads (`pthreads`)
- Thread creation with `pthread_create()`
- Thread synchronization with `pthread_join()`
- Work partitioning
- Shared address spaces
- Independent write regions
- Race conditions
- Synchronization primitives
- Parallel speedup
- Thread overhead
- Cache and memory contention

---

## Summary

This assignment demonstrates how pthreads can be used to parallelize both simple and computationally intensive workloads. The results show that increasing the number of threads can significantly improve performance when the work is divided correctly, but thread-management overhead and shared hardware resources prevent perfectly linear scaling.
