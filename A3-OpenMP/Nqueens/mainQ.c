#include "nqueens.h"
#include <time.h>

void resetBoard(int board[], int n) { for (int i = 0; i < n; i++) board[i] = -1; }

void displayBoard(int board[], int n) {
    for (int i = 0; i < n; i++) printf("%d ", board[i]);
    printf("\n");
}

int main(int argc, char *argv[]) {
    struct timespec start, end;
    int n = 15; // Default size of the board
    int *board = (int *)malloc(n * sizeof(int));
    if (board == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    double time_taken;
    bool solved;

    if (argc > 1) {
        int num_threads = atoi(argv[1]);
        if (num_threads <= 0) {
            fprintf(stderr, "Number of threads must be greater than 0.\n");
            free(board);
            return 1;
        }
        if (num_threads > n) num_threads = n;
        resetBoard(board, n);

        omp_set_dynamic(0);
        omp_set_num_threads(num_threads);

        double openMP_start = omp_get_wtime();
        solved = openMPSolveNQueens(board, n);
        double openMP_end = omp_get_wtime();
        time_taken = openMP_end - openMP_start;
        printf("(OpenMP - %d) ", num_threads);

        if (solved) {
            printf("Solution: ");
            displayBoard(board, n);
            printf("N-Queens solution found in %f seconds\n", time_taken);
        }
        else printf("No solution found in %f seconds\n", time_taken);
        resetBoard(board, n);

        clock_gettime(CLOCK_MONOTONIC, &start);
        solved = pthreadSolveNQueens(board, n, num_threads);
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        printf("(Pthread - %d) ", num_threads);
        if (solved) {
            printf("Solution: ");
            displayBoard(board, n);
            printf("N-Queens solution found in %f seconds\n", time_taken);
        } else printf("No solution found in %f seconds\n", time_taken);
    }
    else {
        resetBoard(board, n);

        clock_gettime(CLOCK_MONOTONIC, &start);
        solved = seqSolveNQueens(board, n);
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        printf("(Sequential) ");
        if (solved) {
            printf("Solution: ");
            displayBoard(board, n);
            printf("N-Queens solution found in %f seconds\n", time_taken);
        } else printf("No solution found in %f seconds\n", time_taken);
    }

    free(board);
    return 0;
}