#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <omp.h>

typedef struct {
    int n;
    int start_row;
    int end_row;

    int *solution;
    bool *found;

    pthread_mutex_t *mutex;
} ThreadData;

bool isSafe(int board[], int row, int col) {
    for (int i = 0; i < col; i++) {
        if (board[i] == row || abs(board[i] - row) == abs(i - col)) return false;
    }
    return true;
}

bool solveNQueensUtil(int board[], int col, int n) {
    if (col == n) return true;
    
    for (int row = 0; row < n; row++) {
        if (isSafe(board, row, col)) {
            board[col] = row;
            if (solveNQueensUtil(board, col + 1, n)) return true;
            board[col] = -1;
        }
    }
    return false;
}

bool seqSolveNQueens(int board[], int n) {
    for (int i = 0; i < n; i++) board[i] = -1;
    return solveNQueensUtil(board, 0, n);
}

bool openMPSolveNQueens(int solution[], int n) {
    int found = 0;

    #pragma omp parallel for schedule(static) shared(found, solution)
    for (int row = 0; row < n; row++) {
        int local_board[n];
        for (int i = 0; i < n; i++) local_board[i] = -1;
        local_board[0] = row;

        if (solveNQueensUtil(local_board, 1, n)) {
            #pragma omp critical
            {
                if (!found) {
                    for (int i = 0; i < n; i++) solution[i] = local_board[i];
                    found = 1;
                }
            }
        }
    }
    return found != 0;
}

void *nQueensWorker(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    int *local_board = (int *)malloc(data->n * sizeof(int));

    if (local_board == NULL) return NULL;
    
    for (int row = data->start_row; row < data->end_row; row++) {
        for (int i = 0; i < data->n; i++) local_board[i] = -1;
        local_board[0] = row;

        if (solveNQueensUtil(local_board, 1, data->n)) {
            pthread_mutex_lock(data->mutex);
            if (!(*data->found)) {
                for (int i = 0; i < data->n; i++) data->solution[i] = local_board[i];
                *data->found = true;
            }

            pthread_mutex_unlock(data->mutex);
            break;
        }
    }
    free(local_board);
    return NULL;
}

bool pthreadSolveNQueens(int solution[], int n, int num_threads) {
    if (num_threads > n) num_threads = n;

    pthread_t threads[num_threads];
    ThreadData data[num_threads];

    pthread_mutex_t mutex;
    pthread_mutex_init(&mutex, NULL);

    bool found = false;
    for (int t = 0; t < num_threads; t++) {
        data[t].n = n;
        data[t].start_row = (t * n) / num_threads;
        data[t].end_row = ((t + 1) * n) / num_threads;

        data[t].solution = solution;
        data[t].found = &found;
        data[t].mutex = &mutex;

        int rc = pthread_create(&threads[t], NULL, nQueensWorker, &data[t]);
        if (rc != 0) {
            fprintf(stderr, "Failed to create thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }

    for (int t = 0; t < num_threads; t++) {
        int rc = pthread_join(threads[t], NULL);
        if (rc != 0) {
            fprintf(stderr, "Failed to join thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }
    pthread_mutex_destroy(&mutex);
    return found;
}