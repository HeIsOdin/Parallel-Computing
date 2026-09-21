// Sequential sums for reference

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) 
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <N>\n", argv[0]);
        return 1;
    }
    struct timespec start, end;

    int N = atoi(argv[1]);
    int *arr = malloc(N * sizeof(int));
    if (!arr) {
        perror("malloc");
        return 1;
    }

    for (int i = 0; i < N; i++) arr[i] = i + 1;
    

    long long total = 0;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < N; i++) total += arr[i];
    clock_gettime(CLOCK_MONOTONIC, &end);
    double duration = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Sum of first %d natural numbers is: %lld, Duration: %f seconds\n", N, total, duration);
    

    printf("Total sum = %lld\n", total);
    free(arr);
    
    return 0;
}
