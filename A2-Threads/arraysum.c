#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <time.h>

#define SIZE 100000000

int arr[SIZE];

long long sumArray(int arr[], int size) {
    long long sum = 0;
    for (int i = 0; i < size; i++) sum += arr[i];
    return sum;
}

int main() {
    struct timespec start, end;
    for (int i = 0; i < SIZE; i++) arr[i] = i + 1; 
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    long long totalSum = sumArray(arr, SIZE);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Total Sum: %lld, Time taken: %f seconds\n", totalSum, time_taken); // 5000000050000000

    return 0;
}