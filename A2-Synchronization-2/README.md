# A2 Synchronization 2 — pthreads

## Overview

This assignment explores several pthread-based parallelization strategies and compares them with sequential execution.

The programs covered are:

- Numerical integration using the trapezoidal rule
- Merge sort using three parallel approaches
  - Segment-based
  - Recursive
  - Thread pool
- Bubble sort using two parallel approaches
  - Chunk-based Bubble Sort
  - Odd-Even Transposition Sort

The main focus is not only correctness, but also how workload division, synchronization, thread creation, and algorithm structure affect performance.

---

# 1. Numerical Integration

## Goal

Approximate pi by integrating:

```text
        4
f(x) = ------
       1 + x²
```

over the interval `[0, 1]` using the trapezoidal rule.

Required configuration:

```c
#define N 1000000000LL
```

## Sequential Version

The sequential implementation computes the trapezoidal sum in one thread.

The endpoints receive half weight:

```c
0.5 * (f(0.0) + f(1.0))
```

and every interior point is added once.

## Parallel Version

The interior interval points are divided among the requested number of pthreads.

Each worker:

1. Receives a start and end range.
2. Computes a private `local_sum`.
3. Uses a mutex only when adding its local result to the shared total.

The proportional partitioning formula handles remainders automatically:

```c
start = 1 + thread_id * (N - 1) / num_threads;
end   = 1 + (thread_id + 1) * (N - 1) / num_threads;
```

Integer indices are important. Earlier use of floating-point loop boundaries caused incorrect behavior when `N` was not evenly divisible by the thread count.

## Synchronization

Most of the work is independent. The mutex is only needed for the final update:

```c
pthread_mutex_lock(&lock);
pi += local_sum;
pthread_mutex_unlock(&lock);
```

Keeping the critical section small reduces synchronization overhead.

## Compile

```bash
gcc p_integrate.c -pthread -o integrate
```

## Run

```bash
./integrate
./integrate 1
./integrate 2
./integrate 3
./integrate 4
```

Running with no thread argument executes the sequential implementation.

---

# 2. Merge Sort

Required configuration:

```c
#define SIZE 100000
```

The sequential implementation is used as the baseline.

The same input data is copied to each approach so that all implementations sort equivalent arrays.

---

## Approach 1 — Segment-Based Parallel Merge Sort

The array is divided into `num_threads` contiguous segments.

Each thread independently performs sequential merge sort on one segment.

Example with four segments:

```text
S0   S1   S2   S3
```

After all segment sorts finish, adjacent sorted segments are merged in parallel:

```text
Round 1:
S0 + S1      S2 + S3

Round 2:
S01 + S23
```

The number of independent merge operations naturally decreases at each level.

The implementation tracks actual segment boundaries rather than repeatedly deriving them from `SIZE / num_threads`. This also allows non-power-of-two thread counts to be handled by carrying an unmatched segment forward to the next merge level.

### Advantages

- Easy initial work partitioning
- Independent segment sorts
- Pairwise merges can also run in parallel

### Limitations

- New pthreads are created for sorting and again for merge levels
- Parallelism decreases as the merge tree approaches the root
- Thread creation overhead can be significant for small arrays

---

## Approach 2 — Recursive Parallel Merge Sort

The recursive implementation divides both:

- the array range
- the available thread budget

At each recursive step:

1. Split the array in half.
2. Split the thread budget between the two halves.
3. Create one pthread for one half.
4. Let the current thread process the other half.
5. Join the created thread.
6. Merge the two sorted halves.

Example thread budget:

```text
        4
      /   \
     2     2
    / \   / \
   1   1 1   1
```

When a branch reaches a thread budget of one, it switches to sequential merge sort.

This is more efficient than creating two new pthreads at every recursive node because the current thread continues doing useful work instead of only waiting.

### Advantages

- Natural fit for merge sort's recursive structure
- Better use of the current thread
- Explicit thread budget prevents uncontrolled thread creation

### Limitations

- Still creates and joins pthreads recursively
- Performance depends on array size and recursion depth
- Merge dependencies reduce available parallelism near the top of the recursion tree

---

## Approach 3 — Thread Pool Merge Sort

The thread-pool implementation creates a fixed number of worker threads once and reuses them for all sorting and merging tasks.

The pool contains:

- Worker pthreads
- A circular task queue
- A mutex protecting queue state
- `not_empty` condition variable
- `not_full` condition variable
- `all_done` condition variable
- `unfinished_tasks` counter

### Workflow

```text
Create worker pool once
        |
Submit initial segment-sort tasks
        |
Wait until all are finished
        |
Submit first merge level
        |
Wait
        |
Submit next merge level
        |
Wait
        |
Continue until one segment remains
        |
Shut down and join workers
```

The workers remove a task while holding the mutex, then execute the task after releasing the mutex. This is important because executing tasks while holding the queue mutex would serialize the worker threads.

`unfinished_tasks` tracks both queued tasks and tasks currently being executed. This is necessary because an empty queue does not mean that all workers have finished their current jobs.

### Advantages

- Worker threads are created only once
- Thread creation/destruction cost is amortized across many tasks
- The same pool handles both sorting and merging

### Limitations

- More synchronization and bookkeeping
- Queue operations require mutex and condition-variable coordination
- For relatively small workloads, task-queue overhead can outweigh the benefit of reusing workers

## Compile

```bash
gcc main_merge.c -pthread -o merge
```

## Run

```bash
./merge
./merge 1
./merge 2
./merge 3
./merge 4
```

Running with no thread argument executes only the sequential version.

---

# 3. Bubble Sort

Both versions use pthreads, but they expose parallelism differently.

Required configuration:

```c
#define SIZE 100000
```

---

## Bubble Sort 1 — Chunk-Based Approach

The array is divided into contiguous chunks.

Each thread performs Bubble Sort comparisons within its own assigned chunk.

Because values must also move between chunks, boundary comparisons are required.

The corrected design separates local work and boundary work into phases:

```text
Local chunk comparisons
        |
Barrier
        |
Boundary comparisons
        |
Barrier
        |
Next pass
```

The barriers prevent a thread from modifying a boundary element at the same time that a neighboring thread is using it.

### Advantages

- Closely resembles ordinary Bubble Sort
- Straightforward chunk partitioning
- Multiple chunks can be processed concurrently

### Limitations

- Frequent synchronization
- Boundary handling is difficult
- Bubble Sort remains O(n²)
- Additional threads can make performance worse when barrier overhead dominates

## Compile

```bash
gcc p_bubble_1.c -pthread -o bubble1
```

## Run

```bash
./bubble1 1
./bubble1 2
./bubble1 3
./bubble1 4
```

---

## Bubble Sort 2 — Odd-Even Transposition Sort

The second version uses Odd-Even Transposition Sort, also called Brick Sort.

The algorithm alternates between two phases.

Even phase:

```text
(0,1) (2,3) (4,5) (6,7) ...
```

Odd phase:

```text
(1,2) (3,4) (5,6) (7,8) ...
```

Pairs within the same phase do not overlap, so they can be processed concurrently.

The independent pairs are distributed across the threads.

After every phase:

```c
pthread_barrier_wait(&barrier);
```

ensures that all threads finish before the next parity begins.

### Advantages

- More naturally parallel than traditional Bubble Sort
- Comparisons within each phase are independent
- Avoids overlapping pair updates within a phase

### Limitations

- Requires a barrier after every phase
- For `SIZE = 100000`, this means a very large number of synchronization points
- Still has O(n²) complexity
- More threads can increase synchronization overhead instead of improving performance

## Compile

```bash
gcc p_bubble_2.c -pthread -o bubble2
```

## Run

```bash
./bubble2 1
./bubble2 2
./bubble2 3
./bubble2 4
```

---

# 4. Combined Compile and Run Command

The following command compiles and executes all implementations:

```bash
gcc p_integrate.c -pthread -o integrate && \
./integrate && ./integrate 1 && ./integrate 2 && ./integrate 3 && ./integrate 4 && \
gcc main_merge.c -pthread -o merge && \
./merge && ./merge 1 && ./merge 2 && ./merge 3 && ./merge 4 && \
gcc p_bubble_1.c -pthread -o bubble1 && \
./bubble1 1 && ./bubble1 2 && ./bubble1 3 && ./bubble1 4 && \
gcc p_bubble_2.c -pthread -o bubble2 && \
./bubble2 1 && ./bubble2 2 && ./bubble2 3 && ./bubble2 4
```

---

# 5. Benchmark Results

## Numerical Integration

| Version | Time |
|---|---:|
| Sequential | 1.818368 s |
| 1 Thread | 1.785477 s |
| 2 Threads | 0.908573 s |
| 3 Threads | 0.766432 s |
| 4 Threads | 0.662055 s |

Four threads produced a speedup of approximately 2.75x over sequential execution.

The small differences in the final digits of pi are normal floating-point effects caused by partial sums being combined in a different order.

---

## Merge Sort

Sequential baseline:

```text
12.754558 ms
```

| Threads | Segment-Based | Recursive | Thread Pool |
|---:|---:|---:|---:|
| 1 | 12.827650 ms | 12.860976 ms | 12.999834 ms |
| 2 | 8.241127 ms | 7.519268 ms | 10.293042 ms |
| 3 | 7.092581 ms | 6.597927 ms | 6.232265 ms |
| 4 | 5.524289 ms | 4.965877 ms | 6.133986 ms |

At four threads, the recursive approach was fastest in this run at 4.965877 ms.

The thread pool performed best at three threads and changed only slightly at four threads. This demonstrates that avoiding repeated thread creation does not guarantee the best performance if queue and synchronization overhead become significant.

---

## Bubble Sort 1

| Threads | Time |
|---:|---:|
| 1 | 20047.017877 ms |
| 2 | 16394.498891 ms |
| 3 | 17994.005082 ms |
| 4 | 20126.902122 ms |

Two threads gave the best result.

Performance declined after two threads because additional synchronization overhead outweighed the extra parallel execution.

---

## Bubble Sort 2

| Threads | Time |
|---:|---:|
| 1 | 15160.157253 ms |
| 2 | 9560.659778 ms |
| 3 | 12275.652843 ms |
| 4 | 13306.935523 ms |

Again, two threads gave the best result.

Odd-Even Transposition Sort was generally faster than the first Bubble Sort approach, but synchronization after every phase limited scaling.

---

# 6. Task 4 Benchmark Table

| Program | Sequential | 1 Thread | 2 Threads | 3 Threads | 4 Threads |
|---|---:|---:|---:|---:|---:|
| Num_Integrate | 1.818368 s | 1.785477 s | 0.908573 s | 0.766432 s | 0.662055 s |
| Merge_approach_1 | 12.754558 ms | 12.827650 ms | 8.241127 ms | 7.092581 ms | 5.524289 ms |
| Merge_approach_2 | 12.754558 ms | 12.860976 ms | 7.519268 ms | 6.597927 ms | 4.965877 ms |
| Merge_approach_3 | 12.754558 ms | 12.999834 ms | 10.293042 ms | 6.232265 ms | 6.133986 ms |
| Bubble_1 | Not measured | 20047.017877 ms | 16394.498891 ms | 17994.005082 ms | 20126.902122 ms |
| Bubble_2 | Not measured | 15160.157253 ms | 9560.659778 ms | 12275.652843 ms | 13306.935523 ms |

A one-thread pthread run is not the same as a true sequential Bubble Sort implementation because it still includes pthread/barrier overhead. Therefore the sequential Bubble Sort cells are left as not measured rather than incorrectly copying the one-thread result.

---

# 7. Performance Conclusions

The benchmarks demonstrate that more threads do not automatically produce better performance.

Numerical integration scaled the most consistently because most of the computation is independent and synchronization is limited to combining partial sums.

Merge sort also benefited from parallelism, but the performance varied by strategy. Segment-based merge sort is simple but repeatedly creates threads. Recursive merge sort maps naturally to the algorithm and performed best at four threads in this benchmark. The thread pool avoids repeatedly creating workers, but task-queue synchronization adds its own overhead.

Bubble Sort showed much weaker scaling. Both Bubble Sort implementations performed best with two threads. Frequent barriers and dependencies between neighboring values limit useful parallelism. Adding more threads eventually increased synchronization overhead enough to reduce performance.

The results reinforce an important principle:

```text
More threads != automatically more speed
```

Parallelism is most useful when there is enough independent work to justify thread creation, scheduling, synchronization, and communication costs.

---

# 8. Key pthread Considerations

When parallelizing these programs, the main considerations were:

- How to divide work evenly
- How to handle remainders
- Which data is shared and which data is private
- Whether threads can safely read shared data concurrently
- Whether multiple threads can write to the same memory
- Where mutexes are actually necessary
- Where barriers or condition variables are necessary
- How to avoid race conditions
- How to avoid excessive synchronization
- How many threads the workload can use effectively
- Whether thread-management overhead is worth the expected speedup
- Whether work has dependencies that limit parallel execution

Different algorithms require different partitioning strategies. Numerical integration divides ranges, segment-based merge sort divides the array into sorted subarrays, recursive merge sort divides both data and thread budget recursively, and Bubble Sort requires synchronization between dependent comparison phases.

---

# 9. Benefits and Challenges of pthreads

## Benefits

- Can execute independent work concurrently
- Can improve performance on multicore processors
- Threads share process memory, making data sharing efficient
- Gives the programmer direct control over thread creation and synchronization
- Supports flexible synchronization primitives such as mutexes, barriers, and condition variables

## Challenges

- Thread creation and synchronization introduce overhead
- Work must be balanced among threads
- Shared-memory access can cause race conditions
- Poor synchronization can cause deadlock or starvation
- Frequent barriers can eliminate parallel speedup
- pthread programs are harder to reason about and debug than sequential programs
- The best thread count depends on the workload and hardware

---

# 10. Task 5 Reflection

From Tasks 1–4, one major observation was that using more threads did not always result in better performance. Numerical integration scaled well because its work was mostly independent. Merge sort also improved with parallel execution, while Bubble Sort gained less because frequent synchronization added significant overhead.

Important considerations when using pthreads included dividing work evenly, handling remainders, avoiding race conditions, and deciding where synchronization such as mutexes or barriers was actually necessary. It was also important to make sure that the amount of work performed by each thread justified the cost of creating and managing those threads.

The main benefits of pthreads are improved performance for suitable workloads, shared-memory access, and direct control over thread behavior. The main challenges are synchronization overhead, load balancing, debugging complexity, and the possibility of race conditions, deadlocks, and starvation.

Overall, effective parallelization depends on both the structure of the algorithm and the amount of independent work available.

---

# 11. Testing and Debugging Notes

Print statements are useful for verifying correctness during development, but they should be commented out before benchmarking because console I/O can significantly distort execution time.

For pthread programs, ThreadSanitizer can also help detect data races:

```bash
gcc program.c -pthread -fsanitize=thread -g -o program_tsan
./program_tsan
```

For performance measurements, `CLOCK_MONOTONIC` is used so elapsed wall-clock time can be measured consistently.

For more reliable benchmarking, each configuration should ideally be executed multiple times and the average or median reported because scheduling, cache state, CPU frequency, and system load can cause run-to-run timing variation.
