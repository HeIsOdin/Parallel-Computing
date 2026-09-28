#include "matrixT.h"

void* matrixMultiplyThread(void* arg) {
    // Divide the rows of each matrix based on thread id
    // compute a portion of the matrix multiplication
    thread_data_t* data = (thread_data_t*)arg;
    int start_row = data->thread_id * N / NUM_THREADS;
    int end_row = (data->thread_id + 1) * N / NUM_THREADS;
    for (int i = start_row; i < end_row; ++i) {
        for (int j = 0; j < N; ++j) {
            for (int k = 0; k < N; ++k) C[i][j] += (A[i][k] * B[k][j]);
        }
    }
    return NULL;
}

void displayMatrix(int** matrix, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) printf("%d ", matrix[i][j]);
        printf("\n");
    }
}

int main() {
    struct timespec start, end;
    // declare thread id and thread data
    pthread_t threads[NUM_THREADS];
    thread_data_t thread_data[NUM_THREADS];
    
    // Dynamically allocate memory for the matrices
    A = (int**)malloc(N * sizeof(int*));
    B = (int**)malloc(N * sizeof(int*));
    C = (int**)malloc(N * sizeof(int*));

    for (int i = 0; i < N; ++i) {
        A[i] = (int*)malloc(N * sizeof(int));
        B[i] = (int*)malloc(N * sizeof(int));
        C[i] = (int*)malloc(N * sizeof(int));
    }

    if (A == NULL || B == NULL || C == NULL) {
        printf("Memory allocation failed!\n");
        return -1;
    }

    // Initialize matrices A and B with values
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            A[i][j] = 1;
            B[i][j] = 1;
            C[i][j] = 0;
        }
    }
    /* if N = 4, the matrices A and B will look like this:
    A           B              C
    1 1 1 1     1 1 1 1       4 4 4 4
    1 1 1 1     1 1 1 1   =   4 4 4 4
    1 1 1 1     1 1 1 1       4 4 4 4
    1 1 1 1     1 1 1 1       4 4 4 4
    */

    printf("Matrices initialized successfully.\n");

    // Create threads to perform matrix multiplication
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; ++i) {
        (thread_data[i]).thread_id = i;
        (thread_data[i]).num_rows = N / NUM_THREADS;  // Each handles an equal portion of rows
        pthread_create(&threads[i], NULL, matrixMultiplyThread, &(thread_data[i]));
    }

    // Wait for all threads to complete
    for (int i = 0; i < NUM_THREADS; ++i) pthread_join(threads[i], NULL);   
    clock_gettime(CLOCK_MONOTONIC, &end);

    printf("Matrix multiplication complete!\n");

    // Optionally, display the resulting matrix C (Not when you are timing :) )
    //displayMatrix(C, N);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken for matrix multiplication: %f seconds\n", time_taken);

    // Free dynamically allocated memory
    for (int i = 0; i < N; ++i) {free(A[i]); free(B[i]); free(C[i]);}
    free(A); free(B); free(C);

    return 0;
}