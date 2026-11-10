#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <omp.h>

typedef struct {
    const int *values;
    int start;
    int end;
    int thread_id;
    int *partial_sums;
} thread_data_t;

int num_threads = 3; // Default number of threads

int sequential_sum(const int values[], int count) {
    int sum = 0;
    for (int i = 0; i < count; i++) sum += values[i];
    return sum;
}

int openmp_sum(const int values[], int count, int num_threads) {
    int sum = 0;

    #pragma omp parallel for num_threads(num_threads) reduction(+:sum)
    for (int i = 0; i < count; i++) sum += values[i];
    return sum;
}

void *sum_worker(void *arg) {
    thread_data_t *data = (thread_data_t *)arg;
    int local_sum = 0;

    for (int i = data->start; i < data->end; i++) local_sum += data->values[i];
    data->partial_sums[data->thread_id] = local_sum;
    return NULL;
}

int pthread_sum(const int values[], int count, int num_threads) {
    pthread_t threads[num_threads];
    thread_data_t thread_data[num_threads];
    int partial_sums[num_threads];

    for (int i = 0; i < num_threads; i++) partial_sums[i] = 0;

    for (int t = 0; t < num_threads; t++) {
        thread_data[t].values = values;
        thread_data[t].start = t * count / num_threads;
        thread_data[t].end = (t + 1) * count / num_threads;
        thread_data[t].thread_id = t;
        thread_data[t].partial_sums = partial_sums;

        pthread_create(&threads[t], NULL, sum_worker, &thread_data[t]);
    }
    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    
    int sum = 0;
    for (int i = 0; i < num_threads; i++) sum += partial_sums[i];
    
    return sum;
}

int main(int argc, char *argv[]) {
    if (argc > 1) num_threads = atoi(argv[1]);
    int values[] = {4, 8, 15, 16, 23, 42};
    int count = (int)(sizeof(values) / sizeof(values[0]));

    int seq_result = sequential_sum(values, count);
    int omp_result = openmp_sum(values, count, num_threads);
    int pthread_result = pthread_sum(values, count, num_threads);

    printf("Sequential sum = %d\n", seq_result);
    printf("OpenMP sum     = %d\n", omp_result);
    printf("Pthreads sum   = %d\n", pthread_result);

    return 0;
}