# A3 — Sequential, OpenMP, and Pthreads

## Overview

This project compares sequential execution, OpenMP, and Pthreads across four problems:

1. Array Sum
2. Trapezoidal Rule Numerical Integration
3. Matrix Multiplication
4. N-Queens

The goal is to compare how the same problem can be implemented sequentially and in parallel, and to examine the differences between OpenMP and Pthreads in terms of code complexity, programmer control, synchronization, workload division, and execution time.

The benchmark thread counts used were:

- Sequential
- 1 thread
- 2 threads
- 5 threads
- 7 threads
- 9 threads

---

## Project Structure

Typical project layout:

```text
A3-OpenMP/
├── arraysum.c
├── numIntegrate.c
├── matrixMul/
│   ├── mainM.c
│   └── matrixMul.h
└── Nqueens/
    ├── mainQ.c
    └── nqueens.h
```

Each program contains:

- A sequential implementation
- An OpenMP implementation
- A Pthreads implementation

When the program is run without a thread-count argument, the sequential version is executed.

When a thread count is supplied, the OpenMP and Pthreads versions are executed using that number of threads.

---

# 1. Array Sum

## Problem

The program sums the integers from 1 through 1,000,000,000.

Expected result:

```text
500000000500000000
```

A sufficiently large integer type is required for the result.

## Sequential Version

The sequential version uses one loop and one accumulator.

Conceptually:

```c
for (...) {
    sum += arr[i];
}
```

Only one execution flow updates the result.

## OpenMP Version

The OpenMP version uses a parallel loop with a reduction:

```c
#pragma omp parallel for reduction(+:sum)
```

OpenMP gives each thread a private partial sum and safely combines the partial sums after the loop.

This avoids a data race on the shared result.

## Pthreads Version

The Pthreads version manually divides the array into ranges.

Each thread receives:

- The array
- A start index
- An end index
- Its own partial sum

Each worker calculates a local result:

```c
local_sum += arr[i];
```

The main thread then waits for every worker with:

```c
pthread_join(...)
```

and combines the partial results.

The range formulas are:

```c
start = (thread_id * size) / num_threads;
end   = ((thread_id + 1) * size) / num_threads;
```

These formulas also handle cases where the work does not divide evenly.

---

# 2. Trapezoidal Rule Numerical Integration

## Problem

The program approximates pi by integrating:

```text
        4
f(x) = ------
       1 + x²
```

over the interval [0, 1].

The benchmark uses:

```text
N = 1,000,000,000 intervals
```

## Sequential Version

The sequential version computes:

- Half-weighted endpoint values
- Every interior point
- The final result multiplied by the interval width

## OpenMP Version

The interior points are parallelized using:

```c
#pragma omp parallel for reduction(+:sum)
```

Each OpenMP thread calculates a partial sum, and OpenMP performs the final reduction.

## Pthreads Version

The Pthreads implementation manually divides the `N - 1` interior points among the worker threads.

Each worker has a private `partial_sum`.

The main thread:

1. Creates the workers with `pthread_create()`
2. Waits using `pthread_join()`
3. Adds all partial sums to the endpoint contribution
4. Multiplies the final sum by the interval width

Small differences in the final digits of pi between thread counts are expected because floating-point addition is not perfectly associative. Parallel execution changes the order in which partial sums are combined.

---

# 3. Matrix Multiplication

## Problem

The program multiplies two 1000 x 1000 matrices.

The input matrices are initialized to 1.

Therefore, each result element should equal:

```text
1000
```

The program checks:

```text
C[0][0] = 1000
```

to verify correctness.

## Sequential Version

The sequential version uses the traditional three nested loops:

```text
for each row i
    for each column j
        for each k
            C[i][j] += A[i][k] * B[k][j]
```

## OpenMP Version

The outer row loop is parallelized.

Conceptually:

```c
#pragma omp parallel for
for (int i = 0; i < n; i++) {
    ...
}
```

Each thread computes different rows of matrix `C`.

No reduction is required because different threads write to different output elements.

## Pthreads Version

The Pthreads implementation divides the rows of `C` among the worker threads.

For each worker:

```c
start_row = (thread_id * n) / num_threads;
end_row   = ((thread_id + 1) * n) / num_threads;
```

Each worker reads shared matrices `A` and `B`, but writes only to its assigned rows of `C`.

Since the write regions do not overlap, no mutex is required for the matrix elements.

---

# 4. N-Queens

## Problem

The N-Queens problem places N queens on an N x N chessboard such that no two queens attack each other.

The benchmark uses:

```text
N = 15
```

The original algorithm uses recursive backtracking.

## Sequential Version

The sequential solver tries possible queen positions one branch at a time and stops as soon as it finds a valid solution.

## OpenMP Version

The possible queen positions in the first column are treated as independent starting branches.

OpenMP distributes those branches among worker threads.

Each worker uses its own local board for recursive backtracking.

When a worker finds a solution, the shared solution is protected using an OpenMP critical section.

## Pthreads Version

The Pthreads implementation also divides the possible first-column starting rows among threads.

Each Pthread:

- Uses its own board
- Searches its assigned starting rows
- Runs the recursive sequential backtracking algorithm below that point

A mutex protects the shared `found` flag and shared solution when a worker finds a valid answer.

Different parallel runs can produce different valid N-Queens solutions because different search branches may finish first.

---

# Compiling

Because the programs contain both OpenMP and Pthreads code, compile with both:

```bash
-pthread -fopenmp
```

## Array Sum

```bash
gcc arraysum.c -pthread -fopenmp -o arraysum
```

## Numerical Integration

```bash
gcc numIntegrate.c -pthread -fopenmp -o numIntegrate
```

## Matrix Multiplication

```bash
gcc matrixMul/mainM.c -pthread -fopenmp -o matrixMulProgram
```

## N-Queens

```bash
gcc Nqueens/mainQ.c -pthread -fopenmp -o nqueens
```

---

# Running

Without an argument, the sequential version runs:

```bash
./arraysum
```

With a thread count, both the OpenMP and Pthreads versions run:

```bash
./arraysum 1
./arraysum 2
./arraysum 5
./arraysum 7
./arraysum 9
```

The same pattern applies to the other programs.

---

# Complete Benchmark Command

```bash
echo -e "\nArraySum" && \
gcc arraysum.c -pthread -fopenmp -o arraysum && \
./arraysum && ./arraysum 1 && ./arraysum 2 && ./arraysum 5 && ./arraysum 7 && ./arraysum 9 && \
echo -e "\nNumIntegrate" && \
gcc numIntegrate.c -pthread -fopenmp -o numIntegrate && \
./numIntegrate && ./numIntegrate 1 && ./numIntegrate 2 && ./numIntegrate 5 && ./numIntegrate 7 && ./numIntegrate 9 && \
echo -e "\nMatrixMul" && \
gcc matrixMul/mainM.c -pthread -fopenmp -o matrixMulProgram && \
./matrixMulProgram && ./matrixMulProgram 1 && ./matrixMulProgram 2 && ./matrixMulProgram 5 && ./matrixMulProgram 7 && ./matrixMulProgram 9 && \
echo -e "\nNQueens" && \
gcc Nqueens/mainQ.c -pthread -fopenmp -o nqueens && \
./nqueens && ./nqueens 1 && ./nqueens 2 && ./nqueens 5 && ./nqueens 7 && ./nqueens 9
```

---

# Benchmark Results

## Array Sum — N = 1,000,000,000

| Version | Sequential | 1 Thread | 2 Threads | 5 Threads | 7 Threads | 9 Threads |
|---|---:|---:|---:|---:|---:|---:|
| Pthreads | 3.694270 s | 3.416491 s | 1.591352 s | 0.687017 s | 0.505841 s | 0.371691 s |
| OpenMP | 3.694270 s | 3.679425 s | 1.787409 s | 0.579320 s | 0.396077 s | 0.527491 s |

The fastest observed Array Sum result was Pthreads with 9 threads at 0.371691 seconds.

OpenMP performed best at 7 threads in this run.

The OpenMP slowdown from 7 to 9 threads shows that increasing the thread count does not always improve performance.

---

## Trapezoidal Rule Integration — N = 1,000,000,000

| Version | Sequential | 1 Thread | 2 Threads | 5 Threads | 7 Threads | 9 Threads |
|---|---:|---:|---:|---:|---:|---:|
| Pthreads | 3.825804 s | 3.420682 s | 1.948417 s | 1.157418 s | 0.894408 s | 0.766582 s |
| OpenMP | 3.825804 s | 3.389436 s | 1.818598 s | 1.039903 s | 0.815306 s | 0.717180 s |

Both implementations showed consistent improvement as additional threads were added.

OpenMP was slightly faster at most tested thread counts.

The fastest observed result was OpenMP with 9 threads at 0.717180 seconds.

---

## Matrix Multiplication — Matrix Size = 1000

| Version | Sequential | 1 Thread | 2 Threads | 5 Threads | 7 Threads | 9 Threads |
|---|---:|---:|---:|---:|---:|---:|
| Pthreads | 5.460457 s | 7.279529 s | 3.791341 s | 2.395868 s | 1.911995 s | 1.615077 s |
| OpenMP | 5.460457 s | 5.277201 s | 3.363777 s | 2.040492 s | 1.925565 s | 1.585274 s |

Matrix multiplication benefited significantly from parallel execution.

The fastest observed result was OpenMP with 9 threads at 1.585274 seconds.

The one-thread Pthreads version was slower than the sequential version because it still paid the cost of thread creation and management without receiving any parallel execution benefit.

---

## N-Queens — N = 15

| Version | Sequential | 1 Thread | 2 Threads | 5 Threads | 7 Threads | 9 Threads |
|---|---:|---:|---:|---:|---:|---:|
| Pthreads | 0.000612 s | 0.000948 s | 0.001741 s | 0.004498 s | 0.004461 s | 0.005661 s |
| OpenMP | 0.000612 s | 0.008381 s | 0.004760 s | 0.003913 s | 0.006677 s | 0.009631 s |

The sequential solver was fastest.

This happened because the sequential search found a valid solution almost immediately.

The parallel versions divided the search tree among multiple workers and introduced thread creation and synchronization overhead.

The extra parallel work was more expensive than the very short sequential search.

This demonstrates that a problem being parallelizable does not automatically mean that parallel execution will be faster.

---

# Pthreads vs OpenMP

## Control

Pthreads provides more direct control over:

- Thread creation
- Thread lifetime
- Work assignment
- Synchronization
- Shared state
- Joining workers

The programmer explicitly calls functions such as:

```c
pthread_create(...)
pthread_join(...)
pthread_mutex_lock(...)
pthread_mutex_unlock(...)
```

OpenMP provides less low-level control but makes common parallel patterns much easier to express.

For example:

```c
#pragma omp parallel for reduction(+:sum)
```

can replace a substantial amount of manual Pthreads code.

## Complexity

OpenMP required significantly less code.

For reductions such as Array Sum and numerical integration, OpenMP automatically handled:

- Worker creation
- Loop partitioning
- Private partial sums
- Synchronization
- Final reduction

With Pthreads, each of these behaviors had to be implemented manually.

Pthreads implementations therefore required:

- Worker functions
- Thread-data structures
- Explicit range calculations
- Thread creation
- Thread joining
- Manual partial-result combination
- Mutexes when shared writable state was necessary

## Performance

Neither API was always faster.

OpenMP performed particularly well for:

- Numerical integration
- Matrix multiplication

Pthreads achieved the best measured Array Sum result at 9 threads.

Performance depended on:

- Workload size
- Thread count
- Scheduling
- Thread creation cost
- Synchronization overhead
- Memory behavior
- CPU scheduling

The overall result was that OpenMP usually provided comparable performance with much less source-code complexity, while Pthreads provided greater explicit control.

---

# Data Races and Synchronization

Different programs required different synchronization strategies.

## Array Sum

OpenMP:

```c
reduction(+:sum)
```

Pthreads:

- Private local sum for every worker
- Separate partial-result slot
- `pthread_join()` before combining results

## Numerical Integration

The same reduction strategy was used.

OpenMP automatically reduced the partial sums.

Pthreads workers calculated separate local sums that were combined after joining.

## Matrix Multiplication

No reduction or mutex was required for matrix elements because each worker wrote to different rows of `C`.

Matrices `A` and `B` were shared read-only.

## N-Queens

The search boards were private to each worker.

Only the final shared solution and solution-found state required protection.

OpenMP used a critical region.

Pthreads used a mutex.

---

# OpenMP Scheduling

The OpenMP loops can use different scheduling policies:

```c
schedule(static)
schedule(dynamic)
schedule(guided)
```

For experimentation, the source can use:

```c
schedule(runtime)
```

The policy can then be selected when the program is launched:

```bash
OMP_SCHEDULE=static ./program 9
OMP_SCHEDULE=dynamic ./program 9
OMP_SCHEDULE=guided ./program 9
```

## Static

Static scheduling assigns loop iterations to threads before the loop begins.

Advantages:

- Low scheduling overhead
- Good for regular workloads

It is a natural match for:

- Array Sum
- Numerical Integration
- Matrix Multiplication

because their loop iterations perform approximately similar amounts of work.

## Dynamic

Dynamic scheduling gives threads additional chunks as they finish previous work.

Advantages:

- Better load balancing for irregular workloads

Disadvantage:

- More runtime scheduling overhead

The chunk size can have a major effect on performance.

Using extremely small dynamic chunks on a loop with one billion iterations can create far more scheduling overhead than useful computation.

## Guided

Guided scheduling starts with relatively large chunks and reduces the chunk size as execution continues.

It attempts to combine:

- Lower initial scheduling overhead
- Better load balancing near the end of the loop

This can be useful for workloads where the cost of iterations is not perfectly uniform.

## N-Queens Scheduling

N-Queens is an irregular search problem.

Different first-column branches may require very different amounts of recursive backtracking.

Because the workload is less predictable, dynamic or guided scheduling can be useful for balancing branches among workers.

---

# Supplementary Scheduling Experiment

A supplementary test was also performed in a sandbox using 9 OpenMP threads and `schedule(runtime)`.

The sandbox exposed only 5 logical CPUs, so running 9 threads oversubscribed the available processors. These results are useful for observing scheduling behavior but should not be treated as direct replacements for measurements taken on the target system.

With practical chunk sizes, the observed times were:

| Program | Static | Dynamic | Guided |
|---|---:|---:|---:|
| Array Sum | 0.684781 s | 0.642882 s | 0.724509 s |
| Numerical Integration | 0.885474 s | 0.824644 s | 0.868017 s |
| Matrix Multiplication | 1.654778 s | 1.688032 s | 1.592943 s |
| N-Queens | 0.003156 s | 0.002516 s | 0.003171 s |

The experiment showed that the scheduling policy and chunk size can materially affect performance.

Default dynamic scheduling was especially expensive on the billion-iteration workloads because very small work assignments caused excessive scheduling overhead.

---

# Main Observations

1. More threads do not automatically mean better performance.

2. Large, regular workloads such as Array Sum, numerical integration, and matrix multiplication benefited substantially from parallel execution.

3. OpenMP usually required much less code than Pthreads.

4. Pthreads gave more explicit control over thread creation, workload division, and synchronization.

5. Reductions are especially concise in OpenMP because the runtime manages private partial results and their final combination.

6. Pthreads requires the programmer to implement the equivalent reduction manually.

7. Matrix multiplication did not need a reduction because different workers could safely compute different rows.

8. N-Queens showed that parallelism can be slower when the sequential algorithm already finds a solution very quickly.

9. The correct synchronization mechanism depends on the problem. Not every shared data structure needs a mutex.

10. Scheduling policy can affect OpenMP performance, particularly when workloads are uneven or the selected chunk size creates significant overhead.

---

# Conclusion

The experiments demonstrated that OpenMP and Pthreads can both successfully parallelize computational workloads, but they operate at different levels of abstraction.

OpenMP provides high-level directives that make common patterns such as parallel loops and reductions concise and relatively easy to implement.

Pthreads exposes lower-level thread management and synchronization, giving the programmer more control at the cost of additional complexity.

The benchmark results also demonstrated that parallel performance depends on more than the number of threads. Workload size, load balance, synchronization, scheduling, thread-management overhead, and the structure of the algorithm all influence the final execution time.

The most effective parallel implementations were those with large amounts of independent work and relatively little synchronization. The experiments also showed that some workloads, such as the tested N-Queens search, may be faster sequentially when the original problem completes before parallel overhead can be recovered.
