# A4 - Now to Distributed Memory: MPI

Overview
--------
This folder contains sequential and MPI versions of the three required programs:

1. Matrix multiplication for 1000 x 1000 all-one matrices
2. Sieve of Eratosthenes for n = 10,000,000
3. Trapezoidal integration with 1,000,000,000 intervals

The sequential programs also call MPI_Init() so MPI_Wtime() can be used for the
required baseline timing. Run the sequential programs directly, not through
mpirun. The MPI programs support uneven work divisions and one process.

Files
-----
matrixSeq.c          Sequential matrix multiplication baseline
matrixMPI.c          MPI matrix multiplication
prime.c              Sequential prime.c starter adapted for MPI_Wtime timing
primeMPI.c           MPI segmented Sieve of Eratosthenes
numIntegrate.c       Sequential trapezoidal integration baseline
numIntegrateMPI.c    MPI trapezoidal integration
Makefile             Builds all six programs
benchmark.sh         Runs the full required benchmark table
A4-MPI.pdf            Benchmark evidence included in the A5 submission folder
README.md             Assignment documentation and run instructions

Implementation
--------------
Matrix Multiplication:
The root process initializes A and B with ones. MPI_Scatterv distributes uneven
row ranges of A, MPI_Bcast gives every process matrix B, and each process computes
its assigned rows of C. MPI_Gatherv returns the rows to the root process. The
timed MPI region includes the broadcast, scatter, computation, gather, and final
barrier. Every value of C must equal 1000.

Sieve of Eratosthenes:
The sequential version retains the supplied prime.c Boolean sieve and
sieveOfEratosthenes() function. Its default output reports the count instead of
printing 664,579 integers, preventing terminal I/O from dominating the benchmark.
Run "./prime --print" only if the original complete prime-list output is wanted.

The MPI version divides the inclusive range 2 through 10,000,000 into contiguous
segments. The root finds the base primes through sqrt(n) and broadcasts them.
Each process marks composites in its own segment, and MPI_Reduce adds the local
prime counts. The timed region includes base-prime generation, broadcasts,
segment marking/counting, reduction, and the final barrier. The expected count is
664579.

Trapezoidal Integration:
The interior indices 1 through N-1 are divided among the processes with 64-bit
index arithmetic. Each process calculates a local sum. MPI_Reduce combines the
sums, and the root adds the two endpoints once. The timed MPI region includes the
local calculations, reduction, and final barrier. The result should be close to
3.141592653589793.

Build
-----
From this folder:

    make clean
    make

The Makefile follows the same straightforward compile-command style used by the
earlier assignments:

    mpicc matrixSeq.c -o matrixSeq
    mpicc matrixMPI.c -o matrixMPI
    mpicc prime.c -o prime
    mpicc primeMPI.c -o primeMPI
    mpicc numIntegrate.c -o numIntegrate
    mpicc numIntegrateMPI.c -o numIntegrateMPI

Run
---
Sequential baselines:

    ./matrixSeq
    ./prime
    ./numIntegrate

MPI versions:

    mpirun --oversubscribe -np 1 ./matrixMPI
    mpirun --oversubscribe -np 2 ./matrixMPI
    mpirun --oversubscribe -np 4 ./matrixMPI
    mpirun --oversubscribe -np 6 ./matrixMPI

Replace matrixMPI with primeMPI or numIntegrateMPI for the other tasks.

Run the complete benchmark:

    ./benchmark.sh

Measured Results
----------------
These are single-run measurements collected in WSL Ubuntu with Open MPI 4.1.6 on
December 9, 2026. Times vary between runs and machines.

                              Sequential   1 process   2 processes   4 processes   6 processes
Matrix Multiplication           3.387720     2.967489      3.091244      1.946348      1.691767
Sieve of Eratosthenes           0.073335     0.083597      0.089794      0.033683      0.018336
Trapezoidal Integration         2.827493     3.623726      1.790497      1.412399      1.061427

The six-process run was fastest for all three programs. Matrix multiplication
improved from 3.387720 seconds sequentially to 1.691767 seconds with six processes,
about a 2.00x speedup. Its two-process result was slightly slower than its
one-process result, showing that communication, memory traffic, and local WSL
scheduling can affect a single measurement.

The sieve decreased from 0.073335 seconds sequentially to 0.018336 seconds with
six processes, about a 4.00x speedup. Its one- and two-process MPI runs were
slower than the sequential baseline because the segmented version also generates
and broadcasts base primes, reduces counts, and synchronizes the processes.

Integration decreased from 2.827493 seconds sequentially to 1.061427 seconds with
six processes, about a 2.66x speedup. Its one-process MPI run took 3.623726
seconds, clearly showing overhead when there is no parallel work to offset MPI
coordination.

Correctness
-----------
All required configurations completed successfully during verification:

- Matrix: every output cell equaled 1000.
- Sieve: every configuration counted exactly 664579 primes.
- Integration: every displayed result was within 0.000000000001 of pi.

Submission Naming
-----------------
The document is titled Assignment 4, but its deliverables explicitly require a
zipped folder named A5. The A5 staging folder follows that written instruction.
The benchmark results, analysis, and terminal screenshots are contained in
A4-MPI.pdf rather than separate benchmark or command-note files. The discussion
post and two peer replies are published directly under D2L Discuss - MPI and are
not included as text files in the submitted folder. The GitHub upload is also a
separate submission step.
