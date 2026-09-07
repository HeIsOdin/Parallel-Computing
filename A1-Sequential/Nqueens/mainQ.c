#include "nqueens.h"
#include <time.h>

int main() {
    struct timespec start, end;
    int n = 8;
    int* board = (int*)malloc(n * sizeof(int));
    if (board == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    for (int i = 0; i < n; i++) board[i] = -1;
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    solveNQueensUtil(board, 0, n);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    
    
    // Display the abstract representation of the board
    for (int i = 0; i < n; i++) printf("%d ", board[i]);
    printf("\n");
    printf("N-Queens solution found in %f seconds\n", time_taken);

    free(board);
    return 0;
}