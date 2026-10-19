# Read-Write Lock and Sobel Edge Detection

## Overview

This assignment covers two synchronization and parallel-programming tasks:

1. A custom **read-write lock** implemented with pthread mutexes and condition variables.
2. A **Sobel Edge Detection** program implemented sequentially, with pthreads, and with OpenMP.

The main goals are to understand synchronization, starvation, thread coordination, work partitioning, and the performance differences between sequential and parallel implementations.

---

# 1. Read-Write Lock

## What is a Read-Write Lock?

A read-write lock allows:

- Multiple readers to access shared data at the same time.
- Only one writer to access the shared data at a time.
- No readers to access the shared data while a writer is active.

The basic rule is:

**Many readers OR one writer, but never both at the same time.**

This is useful when shared data is read frequently but modified less often. A normal mutex would allow only one thread into the protected region at a time, even if several threads only wanted to read.

## Custom Lock Structure

The custom lock uses:

```c
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t readers_ok;
    pthread_cond_t writers_ok;
    int readers;
    int writers;
    int waiting_writers;
} rwlock_t;
```

The fields are used as follows:

- `mutex` protects the internal state of the lock.
- `readers_ok` is used to wake waiting reader threads.
- `writers_ok` is used to wake waiting writer threads.
- `readers` stores the number of active readers.
- `writers` records whether a writer is active.
- `waiting_writers` stores the number of writers currently waiting.

## Reader Behavior

A reader must first lock the internal mutex before checking the lock state.

A reader can enter if no writer is active. After entering, the reader count is incremented.

When a reader finishes, it decrements the reader count. If it is the last active reader and a writer is waiting, it signals a waiting writer.

A stronger writer-preference version can prevent new readers from entering while writers are waiting:

```c
while (lock->writers > 0 || lock->waiting_writers > 0) {
    pthread_cond_wait(&lock->readers_ok, &lock->mutex);
}
```

This prevents a continuous stream of new readers from repeatedly moving ahead of a waiting writer.

## Writer Behavior

A writer must wait while either:

- another writer is active, or
- one or more readers are active.

The correct condition is:

```c
while (lock->writers > 0 || lock->readers > 0)
```

Using `&&` would be incorrect because it would allow a writer to enter when only readers were active or when only another writer was active.

Before waiting, a writer increments `waiting_writers`. After it is allowed to enter, it decrements `waiting_writers` and marks the writer as active.

## Writer Release

When a writer releases the lock:

- the active-writer flag is cleared;
- if other writers are waiting, a writer can be signaled;
- otherwise, all waiting readers can be awakened.

For example:

```c
if (lock->waiting_writers > 0)
    pthread_cond_signal(&lock->writers_ok);
else
    pthread_cond_broadcast(&lock->readers_ok);
```

## Starvation

Starvation happens when a thread remains ready to run but is repeatedly prevented from acquiring the resource.

Simply checking a condition such as:

```c
if (waiting_writers > 3)
```

does not solve starvation. The number of waiting threads tells us how crowded the queue is, but not how long a particular thread has waited.

Also, releasing a lock does not automatically force the thread that just released it to move to the back of a queue. The same thread may compete for the lock again.

A common way to reduce writer starvation is **writer preference**:

- once a writer is waiting, new readers stop entering;
- existing readers finish;
- the waiting writer gets an opportunity to acquire the lock.

A stricter fairness policy can use tickets or FIFO ordering so that threads cannot be bypassed indefinitely.

## Compile and Run

```bash
gcc rw.c -pthread -o rw
./rw
```

---

# 2. Sobel Edge Detection

## Overview

The Sobel operator detects edges by measuring intensity changes in the horizontal and vertical directions.

Two 3x3 kernels are used:

```c
int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};
```

For each interior pixel and each RGB channel, the program:

1. Applies the `Gx` and `Gy` kernels.
2. Computes the horizontal and vertical sums.
3. Calculates the gradient magnitude:

```c
sqrtf((sum_x * sum_x) + (sum_y * sum_y))
```

4. Clamps the result to the range 0-255.
5. Writes the result to the output image.

Border pixels are skipped because a 3x3 kernel requires neighboring pixels.

---

# 3. Sequential Sobel Implementation

The sequential implementation processes the image using nested loops over:

- rows,
- columns,
- RGB channels,
- the 3x3 Sobel kernel.

No parallelism is used.

The sequential version provides the baseline used to measure parallel speedup.

## Timing

The sequential implementation uses:

```c
clock_gettime(CLOCK_MONOTONIC, ...)
```

Only the Sobel computation is timed. Image loading and output-file writing are outside the timed region.

## Compile

```bash
gcc sobel.c -lm -o sobel_seq
```

## Run

```bash
./sobel_seq NGGYU.jpg
./sobel_seq NGGYU2.jpg
```

---

# 4. pthread Sobel Implementation

## Parallelization Strategy

The pthread version divides the image by **contiguous row ranges**.

Each worker thread receives:

```c
start_row
end_row
width
channels
k_offset
input
output
```

Each worker performs the complete Sobel computation for the pixels in its assigned rows.

## Handling the Remainder

The usable number of rows is:

```c
usable_rows = height - 2 * k_offset;
```

The basic number of rows per thread is:

```c
base_rows = usable_rows / num_threads;
```

The remainder is:

```c
remainder = usable_rows % num_threads;
```

The first `remainder` threads receive one extra row.

For example, with 11 usable rows and 4 threads:

```text
Thread 0 -> 3 rows
Thread 1 -> 3 rows
Thread 2 -> 3 rows
Thread 3 -> 2 rows
```

This gives a balanced workload while correctly handling image sizes that are not evenly divisible by the thread count.

## Why No Mutex Is Needed

The input image is shared among all threads, but it is read-only.

The output image is also shared, but each worker writes only to its own assigned rows.

Therefore:

```text
Shared input  -> concurrent reads only
Shared output -> disjoint writes
Local sums    -> private to each thread
```

Since no two worker threads write to the same output element, no mutex is required for the Sobel computation.

## Timing

The pthread version uses:

```c
clock_gettime(CLOCK_MONOTONIC, ...)
```

The timed region includes the parallel Sobel operation, including thread creation and joining.

## Compile

```bash
gcc sobel_pthread.c -pthread -lm -o sobel_pthread
```

## Run

```bash
./sobel_pthread NGGYU.jpg 1
./sobel_pthread NGGYU.jpg 2
./sobel_pthread NGGYU.jpg 3
./sobel_pthread NGGYU.jpg 4
./sobel_pthread NGGYU.jpg 8
```

For three threads:

```bash
./sobel_pthread NGGYU.jpg 3
```

---

# 5. OpenMP Sobel Implementation

## Parallelization Strategy

The OpenMP version parallelizes the row and column loops:

```c
#pragma omp parallel for collapse(2) schedule(static)
```

`collapse(2)` combines the row and column iteration spaces into one larger logical iteration space.

It does **not** create one thread per pixel. OpenMP still uses the requested thread team and distributes the collapsed iterations across those threads.

The RGB-channel loop and the 3x3 kernel loops remain sequential because they contain very little work and parallelizing them separately would add unnecessary overhead.

## Why `schedule(static)` Was Used

Each interior pixel performs almost exactly the same amount of computation:

- 3 color channels,
- 9 kernel positions per channel.

Because the workload is regular, static scheduling is appropriate. It divides the iteration space ahead of time with less scheduling overhead than a dynamic schedule.

## Why Synchronization Is Not Required

Like the pthread implementation:

- the input image is shared but read-only;
- each pixel writes to a unique output location;
- variables such as `sum_x` and `sum_y` are local to each iteration.

Therefore, no `critical`, `atomic`, or explicit mutex is necessary.

## Timing

The appropriate OpenMP timing function is:

```c
double start = omp_get_wtime();

convolve_sobel_color(...);

double end = omp_get_wtime();
double elapsed_time = end - start;
```

## Compile

```bash
gcc sobel_openmp.c -fopenmp -lm -o sobel_openmp
```

## Run

```bash
./sobel_openmp NGGYU.jpg 1
./sobel_openmp NGGYU.jpg 2
./sobel_openmp NGGYU.jpg 3
./sobel_openmp NGGYU.jpg 4
./sobel_openmp NGGYU.jpg 8
```

For three threads:

```bash
./sobel_openmp NGGYU.jpg 3
```

---

# 6. Benchmark Results

Each configuration was executed five times and the average execution time was recorded.

| Implementation | Image | Sequential (s) | 1 Thread (s) | 2 Threads (s) | 3 Threads (s) | 4 Threads (s) | 8 Threads (s) |
|---|---|---:|---:|---:|---:|---:|---:|
| pthreads | NGGYU.jpg | 0.035945 | 0.061596 | 0.029871 | 0.033552 | 0.027897 | 0.016698 |
| pthreads | NGGYU2.jpg | 0.732597 | 0.819033 | 0.477115 | 0.388770 | 0.323854 | 0.187473 |
| OpenMP | NGGYU.jpg | 0.035945 | 0.034434 | 0.023587 | 0.018101 | 0.015001 | 0.014272 |
| OpenMP | NGGYU2.jpg | 0.732597 | 0.719013 | 0.400025 | 0.340017 | 0.298800 | 0.183718 |

## Speedup

Speedup is calculated as:

```text
Speedup = Sequential Time / Parallel Time
```

The strongest results occurred with 8 threads.

For `NGGYU2.jpg`:

```text
Sequential:       0.732597 s
pthreads (8):     0.187473 s
OpenMP (8):       0.183718 s
```

This corresponds to approximately:

```text
pthreads speedup: 3.91x
OpenMP speedup:   3.99x
```

---

# 7. Benchmark Observations

The Sobel Edge Detection benchmark showed that parallel execution improved performance, especially for the larger image. For `NGGYU2.jpg`, the sequential version took 0.732597 seconds, while the 8-thread pthread version took 0.187473 seconds and the 8-thread OpenMP version took 0.183718 seconds. This gave speedups of about 3.91x for pthreads and 3.99x for OpenMP.

The larger image showed more consistent improvement because it had enough work to make the overhead of creating and managing threads less significant. The smaller `NGGYU.jpg` image showed more variation, especially with pthreads. For example, the 3-thread pthread version was slower than the 2-thread version. Since the smaller image finishes very quickly, thread creation, scheduling, cache behavior, and normal system activity can affect the timing more noticeably.

The 1-thread pthread version was slower than the sequential version for both images. This is because the pthread implementation still has to create and join a worker thread, but with only one thread there is no actual parallel execution to make up for that extra overhead.

OpenMP was generally faster than pthreads in these tests. The OpenMP version used `collapse(2)` to parallelize the row and column loops and `schedule(static)` because each pixel requires about the same amount of work. This allowed OpenMP to distribute the work efficiently. The pthread version manually divided the image into row ranges and explicitly created and joined the worker threads.

Performance did not increase perfectly as more threads were added. For example, using 8 OpenMP threads on `NGGYU2.jpg` resulted in about a 3.99x speedup instead of an ideal 8x speedup. This is expected because parallel programs still have overhead from thread management, memory access, cache behavior, hardware contention, and parts of the program that are not parallelized.

Overall, 8 threads gave the best performance among the thread counts tested, and the larger image benefited the most from parallel execution.

---

# 8. Summary

The read-write lock demonstrates how synchronization can allow multiple readers to safely access shared data while still providing exclusive access to writers. Mutexes and condition variables protect the lock state and coordinate waiting threads, while the `waiting_writers` value can be used to implement a writer-preference policy and reduce writer starvation.

The Sobel assignment demonstrates data parallelism. Each output pixel can be calculated independently, making the algorithm well suited to both pthreads and OpenMP. The pthread version manually partitions rows among workers, while OpenMP uses `collapse(2)` and static scheduling to distribute the two-dimensional pixel space automatically.

The benchmark results show that parallelism becomes increasingly beneficial as the amount of work increases. The larger image achieved almost a 4x speedup with eight threads, while the smaller image was more sensitive to thread-management and scheduling overhead.
