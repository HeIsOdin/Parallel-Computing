#include "matrixMul.h"
#include <time.h>

int main() {
    struct timespec start, end;
    // Dynamically allocate memory for the matrices
    int** A = (int**)malloc(N * sizeof(int*));
    int** B = (int**)malloc(N * sizeof(int*));
    int** C = (int**)malloc(N * sizeof(int*));
    
    for (int i = 0; i < N; ++i) {
        A[i] = (int*)malloc(N * sizeof(int));
        B[i] = (int*)malloc(N * sizeof(int));
        C[i] = (int*)malloc(N * sizeof(int));
    }

    if (A == NULL || B == NULL || C == NULL) {
        printf("Memory allocation failed!\n");
        return -1;
    }

    printf("Matrices allocated successfully.\n");

    // Initialize matrices A and B
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) { A[i][j] = 1; B[i][j] = 1; C[i][j] = 0; }
    }
    /*
    if N = 4, the matrices A and B will look like this:
    A           B              C
    1 1 1 1     1 1 1 1       4 4 4 4
    1 1 1 1     1 1 1 1   =   4 4 4 4
    1 1 1 1     1 1 1 1       4 4 4 4
    1 1 1 1     1 1 1 1       4 4 4 4
    */
   

    printf("Matrices initialized successfully.\n");

    clock_gettime(CLOCK_MONOTONIC, &start);
    matrixMultiply(A, B, C, N);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Matrix multiplication complete! Time taken: %f seconds\n", time_taken);

    // Optionally display the resulting matrix C
    //printf("Resulting Matrix C:\n");
    //displayMatrix(C, N);
    /* Expected result using deterministic values above*/
    // 30  24  18
    // 84  69  54
    // 138 114  90

    // Free dynamically allocated memory
    for (int i = 0; i < N; ++i) { free(A[i]); free(B[i]); free(C[i]); }
    free(A); free(B); free(C);

    return 0;
}