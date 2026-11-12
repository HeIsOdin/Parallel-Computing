#include "matrixMul.h"
#include <time.h>

int main(int argc, char *argv[]) {
    struct timespec start, end;

    int **A = (int **)malloc(N * sizeof(int *));
    int **B = (int **)malloc(N * sizeof(int *));
    int **C = (int **)malloc(N * sizeof(int *));

    if (A == NULL || B == NULL || C == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }

    for (int i = 0; i < N; ++i) {
        A[i] = (int *)malloc(N * sizeof(int));
        B[i] = (int *)malloc(N * sizeof(int));
        C[i] = (int *)malloc(N * sizeof(int));

        if (A[i] == NULL || B[i] == NULL || C[i] == NULL) {
            printf("Memory allocation failed!\n");
            return 1;
        }
    }
    printf("Matrices allocated successfully.\n");

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            A[i][j] = 1;
            B[i][j] = 1;
            C[i][j] = 0;
        }
    }
    printf("Matrices initialized successfully.\n");

    double time_taken;

    if (argc > 1) {
        int num_threads = atoi(argv[1]);
        if (num_threads <= 0) {
            fprintf(stderr, "Number of threads must be greater than 0.\n");
            return 1;
        }
        if (num_threads > N) num_threads = N;
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads);

        double openMP_start = omp_get_wtime();
        openMPMatrixMultiply(A, B, C, N);
        double openMP_end = omp_get_wtime();

        time_taken = openMP_end - openMP_start;

        printf("(OpenMP - %d) Matrix multiplication complete! Time taken: %f seconds\n", num_threads, time_taken);

        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) C[i][j] = 0;
        }

        clock_gettime(CLOCK_MONOTONIC, &start);

        pthreadMatrixMultiply(A, B, C, N, num_threads);

        clock_gettime(CLOCK_MONOTONIC, &end);

        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        printf("(Pthread - %d) Matrix multiplication complete! Time taken: %f seconds\n", num_threads, time_taken);
    }
    else {
        clock_gettime(CLOCK_MONOTONIC, &start);
        seqMatrixMultiply(A, B, C, N);
        clock_gettime(CLOCK_MONOTONIC, &end);

        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        printf("(Sequential) Matrix multiplication complete! Time taken: %f seconds\n", time_taken);
    }
    printf("C[0][0] = %d (Expected: %d)\n", C[0][0], N);
    /*
    printf("Resulting Matrix C:\n");
    displayMatrix(C, N);
    */

    for (int i = 0; i < N; ++i) {
        free(A[i]);
        free(B[i]);
        free(C[i]);
    }

    free(A);
    free(B);
    free(C);

    return 0;
}