#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <omp.h>

#define N 1000

typedef struct {
    int **A;
    int **B;
    int **C;
    int n;
    int start_row;
    int end_row;
} ThreadData;

void displayMatrix(int **matrix, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) printf("%d ", matrix[i][j]);
        printf("\n");
    }
}

void seqMatrixMultiply(int **A, int **B, int **C, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) sum += A[i][k] * B[k][j];
            C[i][j] = sum;
        }
    }
}

void openMPMatrixMultiply(int **A, int **B, int **C, int n) {
    #pragma omp parallel for
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) sum += A[i][k] * B[k][j];
            C[i][j] = sum;
        }
    }
}

void *matrixWorker(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    for (int i = data->start_row; i < data->end_row; ++i) {
        for (int j = 0; j < data->n; ++j) {
            int sum = 0;
            for (int k = 0; k < data->n; ++k) sum += data->A[i][k] * data->B[k][j];
            data->C[i][j] = sum;
        }
    }
    return NULL;
}

void pthreadMatrixMultiply(int **A, int **B, int **C, int n, int num_threads) {
    pthread_t threads[num_threads];
    ThreadData data[num_threads];

    for (int t = 0; t < num_threads; ++t) {
        data[t].A = A;
        data[t].B = B;
        data[t].C = C;
        data[t].n = n;

        data[t].start_row = (t * n) / num_threads;

        data[t].end_row = ((t + 1) * n) / num_threads;

        int rc = pthread_create(&threads[t], NULL, matrixWorker, &data[t]);

        if (rc != 0) {
            fprintf(stderr, "Failed to create thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }

    for (int t = 0; t < num_threads; ++t) {
        int rc = pthread_join(threads[t], NULL);
        if (rc != 0) {
            fprintf(stderr, "Failed to join thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }
}