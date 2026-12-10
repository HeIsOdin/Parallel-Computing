#include <stdbool.h>
#include <string.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 10000000

long long sieveOfEratosthenes(bool *is_prime, int n, int print_primes) {
    long long count = 0;

    for (int p = 2; (long long)p * p <= n; p++) {
        if (is_prime[p]) {
            for (int i = p * p; i <= n; i += p) is_prime[i] = false;
        }
    }

    for (int i = 2; i <= n; i++) {
        if (is_prime[i]) count++;
    }

    if (print_primes) {
        printf("Prime numbers up to %d are:\n", n);
        for (int i = 2; i <= n; i++) {
            if (is_prime[i]) printf("%d ", i);
        }
        printf("\n");
    }

    return count;
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    bool *is_prime = (bool *)malloc((N + 1) * sizeof(bool));
    if (is_prime == NULL) {
        printf("Memory allocation failed!\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    for (int i = 0; i <= N; i++) is_prime[i] = true;
    is_prime[0] = is_prime[1] = false;

    int print_primes = argc > 1 && strcmp(argv[1], "--print") == 0;

    double start = MPI_Wtime();
    long long count = sieveOfEratosthenes(is_prime, N, print_primes);
    double end = MPI_Wtime();

    printf("(Sequential) There are %lld primes less than or equal to %d.\n", count, N);
    printf("Time taken: %f seconds\n", end - start);

    free(is_prime);
    MPI_Finalize();
    return 0;
}
