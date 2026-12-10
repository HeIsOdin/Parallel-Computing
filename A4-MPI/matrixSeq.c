#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000

void matrixMultiply(int *A, int *B, int *C, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) sum += A[i * n + k] * B[k * n + j];
            C[i * n + j] = sum;
        }
    }
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int *A = (int *)malloc((size_t)N * N * sizeof(int));
    int *B = (int *)malloc((size_t)N * N * sizeof(int));
    int *C = (int *)malloc((size_t)N * N * sizeof(int));

    if (A == NULL || B == NULL || C == NULL) {
        printf("Memory allocation failed!\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    printf("Matrices allocated successfully.\n");

    for (int i = 0; i < N * N; ++i) {
        A[i] = 1;
        B[i] = 1;
        C[i] = 0;
    }
    printf("Matrices initialized successfully.\n");

    double start = MPI_Wtime();
    matrixMultiply(A, B, C, N);
    double end = MPI_Wtime();

    printf("(Sequential) Matrix multiplication complete! Time taken: %f seconds\n", end - start);

    free(A);
    free(B);
    free(C);

    MPI_Finalize();
    return 0;
}
