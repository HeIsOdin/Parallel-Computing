#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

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
        }
    }

    return false;
}