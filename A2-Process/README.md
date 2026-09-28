# Process-Based Parallel Computing

This project explores **processes and multiprocessing in C** as part of a Parallel Computing course. It contains two exercises:

1. **Parallel Array Summation** — compares sequential execution with 1, 2, 3, and 4 processes.
2. **Star Wars Process Demo** — demonstrates how `fork()` creates independent child processes with separate memory spaces.

---

## Files

- `seq_sum.c` — sequential array summation
- `parallel_sums.c` — process-based parallel array summation
- `starwars.c` — process creation and memory-isolation demonstration

---

# Task 1: Sequential vs. Parallel Array Sum

## Objective

The goal of this task is to compare the execution time of a sequential summation program with a multiprocessing version.

The program creates an array containing the first `N` natural numbers and calculates their sum.

For the parallel version, the array is divided into contiguous sections and assigned to multiple child processes. Each child calculates a partial sum and sends its result back to the parent through a pipe. The parent waits for all children, collects the partial sums, and combines them into the final result.

For `N = 100,000,000`, the expected sum is:

```text
5000000050000000
```

## Parallel Partitioning

Each process receives a contiguous section of the array using:

```c
int begin = i * N / NUM_PROCESSES;
int finish = (i + 1) * N / NUM_PROCESSES;
```

This approach works even when `N` is not evenly divisible by the number of processes and ensures that every array element is processed exactly once.

Using contiguous sections also improves cache locality compared with assigning every fourth element to a different process.

## Timing Results

| Program | Sequential | 1 Process | 2 Processes | 3 Processes | 4 Processes |
|---|---:|---:|---:|---:|---:|
| Time Taken | 0.166506 s | 0.094177 s | 0.048954 s | 0.048359 s | 0.053413 s |

The parallel timing includes process-related overhead such as process creation, scheduling, pipes, synchronization, and collecting the partial sums.

## Observations

Multiprocessing significantly reduced the execution time compared with the sequential version. The largest improvement occurred when moving from one process to two processes. The three-process version produced the fastest result in this run, while the four-process version was slightly slower.

This shows that adding more processes does not always produce a proportional increase in performance. Multiple processes can perform different portions of the computation at the same time, but they also introduce overhead. Processes must be created and scheduled, results must be communicated back to the parent, and all processes compete for shared resources such as memory bandwidth and cache.

The individual worker processes may also finish at different times. The total program cannot complete until the slowest child has finished, which can reduce the benefit of adding additional processes.

## Advantages of Multiprocessing

- Work can be divided among multiple CPU cores.
- Independent sections of a large problem can execute concurrently.
- Large workloads can complete faster than a purely sequential implementation.
- Each process has its own address space, providing isolation between workers.

## Challenges of Multiprocessing

- Creating processes with `fork()` introduces overhead.
- Inter-process communication, such as pipes, adds additional work.
- The parent must synchronize with child processes using functions such as `wait()`.
- Processes may be scheduled differently by the operating system.
- More processes can increase contention for cache and memory bandwidth.
- Performance does not necessarily continue improving as the number of processes increases.

---

# Task 2: Star Wars Process Demonstration

## Objective

The `starwars.c` program creates four child processes using `fork()`. Each child represents a Star Wars character and modifies its own copy of the Millennium Falcon's shield power.

The initial shield power is:

```text
50%
```

The child processes make the following adjustments:

| Character | Shield Adjustment | Child's Result |
|---|---:|---:|
| Luke | +25% | 75% |
| Han | +20% | 70% |
| Chewbacca | +30% | 80% |
| Leia | +15% | 65% |

The parent waits for all four child processes before exiting.

## Why Does the Final Shield Power Stay at 50%?

When `fork()` creates a child process, the child receives its own separate process address space. The child initially has the same values as the parent, but modifications made by the child do not directly modify the parent's variables.

Therefore, every child begins with:

```c
shield_power = 50;
```

Luke changes his copy to 75%, Han changes his copy to 70%, Chewbacca changes his copy to 80%, and Leia changes her copy to 65%.

The parent's copy is never changed, so after all children finish, the parent still prints:

```text
50%
```

If the processes needed to modify the same value, the program would need an inter-process communication mechanism such as shared memory.

## Why Does the Output Order Change?

After the child processes are created, they execute independently. The operating system scheduler decides which process receives CPU time and when it runs.

Because the children are executing concurrently, their output is not guaranteed to appear in the same order in which the processes were created.

For example, one run could display:

```text
Luke
Han
Chewbacca
Leia
```

while another could display:

```text
Han
Leia
Luke
Chewbacca
```

Both are valid.

The parent's `wait()` call guarantees that all child processes finish before the parent exits, but it does not control the order in which the children execute.

---

# Compilation and Execution

## Sequential Sum

```bash
gcc seq_sum.c -o seq_sum
./seq_sum 100000000
```

## Parallel Sum

Change `NUM_PROCESSES` in `parallel_sums.c` to the desired value:

```c
#define NUM_PROCESSES 4
```

Then compile and run:

```bash
gcc parallel_sums.c -o parallel_sums
./parallel_sums 100000000
```

## Star Wars Program

```bash
gcc starwars.c -o starwars
./starwars
```

---

# Key Concepts Demonstrated

These exercises demonstrate several important concepts in process-based parallel computing:

- `fork()` and child-process creation
- independent process address spaces
- concurrent execution
- process scheduling
- synchronization with `wait()`
- inter-process communication using pipes
- workload partitioning
- cache locality
- multiprocessing overhead
- speedup and diminishing returns

Together, the programs show both the benefits and limitations of using multiple processes to perform work in parallel.
