#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <time.h>

#define SIZE 10000

int sumArray(int arr[], int size) {
    int sum = 0;
    for (int i = 0; i < size; i++) sum += arr[i];
    return sum;
}

int main() {
    struct timespec start, end;
    int arr[SIZE];
    for (int i = 0; i < SIZE; i++) arr[i] = i + 1; 
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    int totalSum = sumArray(arr, SIZE);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Total Sum: %d\n, Time taken: %f seconds\n", totalSum, time_taken); // Expected output: Total Sum: 50005000

    return 0;
}