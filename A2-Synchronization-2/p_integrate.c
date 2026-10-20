#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define N 1000000000LL
#define NUM_THREADS 4

double h = 1.0 / (double)N;
double pi = 0.0;
pthread_mutex_t lock;

typedef struct {
    int thread_id;
    int num_threads;
} thread_data;

double f(double x) {
    return 4.0 / (1.0 + x * x);
}

double sequential_trapezoidalRule() {
    double sum = 0.5 * (f(0.0) + f(1.0));

    for (long long i = 1; i < N; i++) {
        double x = i * h;
        sum += f(x);
    }

    return sum * h;
}

void *worker(void *arg) {
    thread_data *data = (thread_data *)arg;
    int thread_id = data->thread_id;
    int num_threads = data->num_threads;
    long long interior_points = N - 1;
    long long start = 1 + (long long)thread_id * interior_points / num_threads;
    long long end = 1 + (long long)(thread_id + 1) * interior_points / num_threads;
    double local_sum = 0.0;

    for (long long i = start; i < end; i++) {
        double x = i * h;
        local_sum += f(x);
    }

    pthread_mutex_lock(&lock);
    pi += local_sum;
    pthread_mutex_unlock(&lock);

    return NULL;
}

void parallel_trapezoidalRule(int num_threads) {
    pi = 0.5 * (f(0.0) + f(1.0));

    if (pthread_mutex_init(&lock, NULL) != 0) {
        fprintf(stderr, "Failed to initialize mutex.\n");
        exit(EXIT_FAILURE);
    }

    pthread_t threads[num_threads];
    thread_data thread_args[num_threads];

    for (int i = 0; i < num_threads; i++) {
        thread_args[i].thread_id = i;
        thread_args[i].num_threads = num_threads;

        int result = pthread_create(&threads[i], NULL, worker, &thread_args[i]);
        if (result != 0) {
            fprintf(stderr, "Failed to create thread %d.\n", i);
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    pi *= h;
    pthread_mutex_destroy(&lock);
}

int main(int argc, char *argv[]) {
    struct timespec start, end;
    int num_threads = 0;

    if (argc > 1) {
        num_threads = atoi(argv[1]);

        if (num_threads <= 0 || num_threads > NUM_THREADS) {
            fprintf(stderr, "Invalid number of threads. Using sequential version.\n");
            num_threads = 0;
        }
    }

    printf("\nUsing %d threads for trapezoidal rule.\n", num_threads);
    clock_gettime(CLOCK_MONOTONIC, &start);

    if (num_threads > 0) {
        parallel_trapezoidalRule(num_threads);
    } else {
        pi = sequential_trapezoidalRule();
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec)
        + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Estimated value of pi (using %s): %.15f\n",
        num_threads > 0 ? "parallel" : "sequential", pi);
    printf("Time taken: %.6f seconds\n", time_taken);

    return 0;
}
