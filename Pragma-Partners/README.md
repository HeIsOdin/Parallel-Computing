# Pragma Partners — OpenMP Reduction and Pthreads Presentation

**Presenter:** Benjamin  
**Group:** Pragma Partners

This package supports Benjamin's final 10–15 minute segment of the Pragma Partners group presentation.

The presentation briefly acknowledges the earlier OpenMP material once, then explains each concept only where it first becomes relevant rather than repeatedly referring back to previous presenters.

## Files

- `01_sequential_original.c` — unchanged public sequential array-sum baseline.
- `02_openmp_reduction.c` — OpenMP-only adaptation using `reduction(+:sum)`.
- `03_pthreads_reduction.c` — Pthreads-only adaptation using per-thread partial sums and `pthread_join`.
- `04_final_combined.c` — final edited source containing sequential, OpenMP, and Pthreads implementations together.
- `05_presentation_script.md` — revised 10–15 minute script for Benjamin.
- `SOURCE_AND_LICENSE.md` — source attribution and license information.

## Build

Sequential:

```bash
gcc 01_sequential_original.c -o sequential_sum
```

OpenMP:

```bash
gcc 02_openmp_reduction.c -fopenmp -o openmp_sum
```

Pthreads:

```bash
gcc 03_pthreads_reduction.c -pthread -o pthread_sum
```

Combined:

```bash
gcc 04_final_combined.c -fopenmp -pthread -o sum_demo
```

## Expected combined output

```text
Sequential sum = 108
OpenMP sum     = 108
Pthreads sum   = 108
```

