#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define N 1000000000LL // intervals
#define NUM_THREADS 4

double h = 1.0 / N;
double pi = 0.0;
pthread_mutex_t lock;

typedef struct {
    double thread_id;
    double num_threads;
} thread_data;

double f(double x) {
    return 4.0 / (1.0 + x * x);
}

double sequential_trapezoidalRule() {
    double sum = 0.5 * (f(0) + f(1)); // Initial sum with endpoints

    for (int i = 1; i < N; i++) {
        double x = i * h;
        sum += f(x);
    }

    return sum * h; // Final approximation of the integral
}

void *worker(void *arg) {
    thread_data *data = (thread_data *)arg;
    double thread_id = data->thread_id;
    double num_threads = data->num_threads;
    double local_sum = 0.0;
    double start = thread_id * N / num_threads;
    double end = (thread_id + 1) * N / num_threads;

    for (double i = start; i < end; i++) {
        double x_i = i * h;
        double x_next = (i + 1) * h;
        local_sum += (f(x_i) + f(x_next)) * h / 2.0;
    }

    pthread_mutex_lock(&lock);
    // Update the shared global variable
    pi += local_sum;
    pthread_mutex_unlock(&lock);

    return NULL;
}

void parallel_trapezoidalRule(int num_threads) {
    if (pthread_mutex_init(&lock, NULL) != 0) {
        fprintf(stderr, "Failed to initialize mutex\n");
        exit(EXIT_FAILURE);
    }
    pthread_t threads[num_threads];
    thread_data thread_args[num_threads];

    for (int i = 0; i < num_threads; i++) {
        thread_args[i].thread_id = i;
        thread_args[i].num_threads = num_threads;
        pthread_create(&threads[i], NULL, worker, &thread_args[i]);
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    pthread_mutex_destroy(&lock);
}

int main(int argc, char *argv[]) {
    struct timespec start, end;
    int num_threads;

    if (argc > 1) {
        num_threads = atoi(argv[1]);
        if (num_threads <= 0 || num_threads > NUM_THREADS) {
            fprintf(stderr, "Invalid number of threads. Using default: %d\n", 0);
            num_threads = 0;
        }
    } else num_threads = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    if (num_threads > 0) parallel_trapezoidalRule(num_threads);
    else pi = sequential_trapezoidalRule();
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Estimated value of π (using %s): %.15f\n", num_threads > 0 ? "parallel" : "sequential", pi);
    printf("Time taken: %.6f seconds\n", time_taken);

    return 0;
}