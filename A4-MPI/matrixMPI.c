#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000

void matrixMultiply(int *A, int *B, int *C, int rows, int n) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) sum += A[i * n + k] * B[k * n + j];
            C[i * n + j] = sum;
        }
    }
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int *counts = (int *)malloc(size * sizeof(int));
    int *displacements = (int *)malloc(size * sizeof(int));
    int rows = N / size + (rank < N % size);

    if (counts == NULL || displacements == NULL) {
        printf("Memory allocation failed on process %d!\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    int offset = 0;
    for (int process = 0; process < size; ++process) {
        int process_rows = N / size + (process < N % size);
        counts[process] = process_rows * N;
        displacements[process] = offset;
        offset += counts[process];
    }

    int *A = NULL;
    int *C = NULL;
    int *B = (int *)malloc((size_t)N * N * sizeof(int));
    int *localA = (int *)malloc((size_t)(rows > 0 ? rows : 1) * N * sizeof(int));
    int *localC = (int *)malloc((size_t)(rows > 0 ? rows : 1) * N * sizeof(int));

    if (rank == 0) {
        A = (int *)malloc((size_t)N * N * sizeof(int));
        C = (int *)malloc((size_t)N * N * sizeof(int));
    }

    if (B == NULL || localA == NULL || localC == NULL ||
        (rank == 0 && (A == NULL || C == NULL))) {
        printf("Memory allocation failed on process %d!\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        printf("Matrices allocated successfully.\n");
        for (int i = 0; i < N * N; ++i) {
            A[i] = 1;
            B[i] = 1;
            C[i] = 0;
        }
        printf("Matrices initialized successfully.\n");
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    MPI_Bcast(B, N * N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatterv(A, counts, displacements, MPI_INT, localA, counts[rank], MPI_INT, 0, MPI_COMM_WORLD);

    matrixMultiply(localA, B, localC, rows, N);

    MPI_Gatherv(localC, counts[rank], MPI_INT, C, counts, displacements, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Barrier(MPI_COMM_WORLD);
    double end = MPI_Wtime();

    if (rank == 0) {
        printf("(MPI - %d processes) Matrix multiplication complete! Time taken: %f seconds\n", size, end - start);
    }

    free(A);
    free(B);
    free(C);
    free(localA);
    free(localC);
    free(counts);
    free(displacements);

    MPI_Finalize();
    return 0;
}
