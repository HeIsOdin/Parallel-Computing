#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>
#include <pthread.h>

#define SIZE 1000000000

typedef struct {
    int *arr;
    int start;
    int end;
    long long partial_sum;
} ThreadData;

long long seqSumArray(int arr[], int size) {
    long long sum = 0;
    for (int i = 0; i < size; i++) sum += arr[i];
    return sum;
}

void* sumWorker(void* arg) {
    ThreadData *data = (ThreadData *)arg;
    long long local_sum = 0;

    for (int i = data->start; i < data->end; i++) local_sum += data->arr[i];

    data->partial_sum = local_sum;
    return NULL;
}

long long pthreadSumArray(int arr[], int size, int num_threads) {
    pthread_t threads[num_threads];
    ThreadData data[num_threads];

    for (int t = 0; t < num_threads; t++) {
        data[t].arr = arr;
        data[t].start = (t * (long long) size) / num_threads;
        data[t].end = ((t + 1) * (long long) size) / num_threads;
        data[t].partial_sum = 0;
        int rc = pthread_create(&threads[t], NULL, sumWorker, &data[t]);
        if (rc != 0) {
            fprintf(stderr, "Failed to create thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }

    long long sum = 0;
    for (int t = 0; t < num_threads; t++) {
        int rc = pthread_join(threads[t], NULL);
        if (rc != 0) {
            fprintf(stderr, "Failed to join thread %d\n", t);
            exit(EXIT_FAILURE);
        }
        sum += data[t].partial_sum;
    }

    return sum;
}

long long openMPSumArray(int arr[], int size) {
    long long sum = 0;

    #pragma omp parallel for reduction(+:sum)
    for (int i = 0; i < size; i++) sum += arr[i];
    return sum;
}

int arr[SIZE];

int main(int argc, char* argv[]) {
    struct timespec start, end;
    for (int i = 0; i < SIZE; i++) arr[i] = i + 1;
    double time_taken;
    long long total_sum;

    if (argc > 1) {
        int num_threads = atoi(argv[1]);
        if (num_threads <= 0) {
            fprintf(stderr, "Number of threads must be greater than 0.\n");
            return 1;
        }
        if (num_threads > SIZE) num_threads = SIZE;
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads);

        double openMP_start = omp_get_wtime();
        total_sum = openMPSumArray(arr, SIZE);
        double openMP_end = omp_get_wtime();
        time_taken = openMP_end - openMP_start;
        printf("(OpenMP - %d) Total Sum: %lld, Time taken: %f seconds\n", num_threads, total_sum, time_taken);

        clock_gettime(CLOCK_MONOTONIC, &start);
        total_sum = pthreadSumArray(arr, SIZE, num_threads);
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
        printf("(Pthread - %d) Total Sum: %lld, Time taken: %f seconds\n", num_threads, total_sum, time_taken);
    } else {
        clock_gettime(CLOCK_MONOTONIC, &start);
        total_sum = seqSumArray(arr, SIZE);
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
        printf("(Sequential) Total Sum: %lld, Time taken: %f seconds\n", total_sum, time_taken);
    }
    return 0;
}