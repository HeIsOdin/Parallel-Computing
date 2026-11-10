#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <omp.h>

/*
 * Original source:
 * "02_array_sum.c"
 * Repository: sanaamironov/learn-c-programming
 * Path: src/03_functions_arrays/02_array_sum.c
 * GitHub: https://github.com/sanaamironov/learn-c-programming
 *
 * Original code licensed under the MIT License.
 * This program was adapted for educational purposes to demonstrate
 * sequential, OpenMP, and Pthreads implementations of array summation.
 */

typedef struct {
    int thread_id;
    int* arr;
    int start;
    int end;
    int* partial_sums;
} thread_data_t;

int num_threads = 3;

int sequential_sum(int* arr, int count) {
    int sum = 0;

    for (int i = 0; i < count; i++) sum += arr[i];
    return sum;
}

int openmp_sum(int* arr, int count, int num_threads) {
    int sum = 0;

    #pragma omp parallel for num_threads(num_threads) reduction(+:sum)
    for (int i = 0; i < count; i++) sum += arr[i];
    return sum;
}

void* sum_worker(void* arg) {
    thread_data_t* data = (thread_data_t*)arg;
    int start = data->start;
    int end = data->end;
    int thread_id = data->thread_id;

    for(int i = start; i < end; i++) data->partial_sums[thread_id] += data->arr[i];
}

int pthread_sum(int* arr, int count, int num_threads) {
    pthread_t threads[num_threads];
    int thread_ids[num_threads];
    int partial_sums[num_threads];
    int sum = 0;

    for(int i = 0; i < num_threads; i++) {
        partial_sums[i] = 0;
        thread_data_t* data = malloc(sizeof(thread_data_t));
        data->arr = arr;
        data->partial_sums = partial_sums;
        data->thread_id = i;
        data->start = i * count / num_threads;
        data->end = (i + 1) * count / num_threads;
        pthread_create(&threads[i], NULL, sum_worker, data);
    }
    for(int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    for(int i = 0; i < num_threads; i++) sum += partial_sums[i];
    return sum;
}

int main(int argc, char* argv[]) {
    int values[] = {4, 8, 15, 16, 23, 42};
    int count = (int)(sizeof(values) / sizeof(values[0]));
    if (argc > 1) num_threads = atoi(argv[1]);
    
    int seq_sum = sequential_sum(values, count);
    int omp_sum = openmp_sum(values, count, num_threads);
    int ptd_sum = pthread_sum(values, count, num_threads);
    printf("Sequential Sum = %d\n", seq_sum);
    printf("OpenMP Sum     = %d\n", omp_sum);
    printf("Pthreads Sum   = %d\n", ptd_sum);
    return 0;
}