#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 10000000

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    long long numbers = N - 1;
    long long low = 2 + rank * numbers / size;
    long long high = 1 + (rank + 1) * numbers / size;
    long long local_size = high - low + 1;

    char *marked = (char *)calloc((size_t)(local_size > 0 ? local_size : 1), sizeof(char));
    int limit = 1;
    while ((long long)(limit + 1) * (limit + 1) <= N) limit++;
    int *base_primes = (int *)malloc((limit + 1) * sizeof(int));
    char *small_marked = rank == 0 ? (char *)calloc((size_t)limit + 1, sizeof(char)) : NULL;

    if (marked == NULL || base_primes == NULL || (rank == 0 && small_marked == NULL)) {
        printf("Memory allocation failed on process %d!\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    int base_count = 0;
    if (rank == 0) {
        for (int prime = 2; prime * prime <= limit; ++prime) {
            if (!small_marked[prime]) {
                for (int multiple = prime * prime; multiple <= limit; multiple += prime) {
                    small_marked[multiple] = 1;
                }
            }
        }

        for (int number = 2; number <= limit; ++number) {
            if (!small_marked[number]) base_primes[base_count++] = number;
        }
    }

    MPI_Bcast(&base_count, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(base_primes, base_count, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < base_count; ++i) {
        long long prime = base_primes[i];
        long long first = ((low + prime - 1) / prime) * prime;
        if (first < prime * prime) first = prime * prime;

        for (long long multiple = first; multiple <= high; multiple += prime) {
            marked[multiple - low] = 1;
        }
    }

    long long local_count = 0;
    for (long long i = 0; i < local_size; ++i) {
        if (!marked[i]) local_count++;
    }

    long long total_count = 0;
    MPI_Reduce(&local_count, &total_count, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Barrier(MPI_COMM_WORLD);
    double end = MPI_Wtime();

    if (rank == 0) {
        printf("(MPI - %d processes) There are %lld primes less than or equal to %d.\n", size, total_count, N);
        printf("Time taken: %f seconds\n", end - start);
    }

    free(marked);
    free(base_primes);
    free(small_marked);

    MPI_Finalize();
    return 0;
}
