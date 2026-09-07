#define _POSIX_C_SOURCE 199309L

#include "sorts.c"
#include <time.h>

int main() {
    srand(time(NULL));
    struct timespec start, end;
    // Dynamically allocate arrays
    int *arr1 = (int*)malloc(SIZE * sizeof(int));
    int *arr2 = (int*)malloc(SIZE * sizeof(int));

    if (!arr1 || !arr2) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    // Populate arrays with random values
    for (int i = 0; i < SIZE; i++) {
        int val = rand() % MAX_VAL;
        arr1[i] = val;
        arr2[i] = val;
    }

    printf("Original array:\n");
    printArray(arr1, SIZE);

    clock_gettime(CLOCK_MONOTONIC, &start);
    mergeSort(arr1, 0, SIZE - 1);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Sorted with Merge Sort:\n");
    printArray(arr1, SIZE);
    printf("Merge Sort took %f seconds\n", time_taken);

    clock_gettime(CLOCK_MONOTONIC, &start);
    bubbleSort(arr2, SIZE);
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Sorted with Bubble Sort:\n");
    printArray(arr2, SIZE);
    printf("Bubble Sort took %f seconds\n", time_taken);

    free(arr1);
    free(arr2);

    return 0;
}