#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>
#include <pthread.h>

#define N 1000000000

typedef struct {
    int start;
    int end;
    double h;
    double partial_sum;
} ThreadData;

double f(double x) { return 4.0 / (1.0 + x * x); }

double seqTrapezoidalRule() {
    double h = 1.0 / N;
    double sum = 0.5 * (f(0.0) + f(1.0));

    for (int i = 1; i < N; i++) sum += f((double)(i * h));
    return sum * h;
}

void* integrateWorker(void* arg) {
    ThreadData *data = (ThreadData *)arg;
    double local_sum = 0.0;

    for (int i = data->start; i < data->end; i++) local_sum += f((double)(i * data->h));
    data->partial_sum = local_sum;
    return NULL;
}

double pthreadTrapezoidalRule(int num_threads) {
    pthread_t threads[num_threads];
    ThreadData data[num_threads];

    double h = 1.0 / N;
    int interior_points = N - 1;

    for (int t = 0; t < num_threads; t++) {
        data[t].start = 1 + (t * (long long) interior_points) / num_threads;
        data[t].end = 1 + ((t + 1) * (long long) interior_points) / num_threads;
        data[t].h = h;
        data[t].partial_sum = 0.0;

        int rc = pthread_create(&threads[t], NULL, integrateWorker, &data[t]);

        if (rc != 0) {
            fprintf(stderr, "Failed to create thread %d\n", t);
            exit(EXIT_FAILURE);
        }
    }

    double sum = 0.5 * (f(0.0) + f(1.0));

    for (int t = 0; t < num_threads; t++) {
        int rc = pthread_join(threads[t], NULL);

        if (rc != 0) {
            fprintf(stderr, "Failed to join thread %d\n", t);
            exit(EXIT_FAILURE);
        }
        sum += data[t].partial_sum;
    }

    return sum * h;
}

double openMPTrapezoidalRule() {
    double h = 1.0 / N;
    double sum = 0.5 * (f(0.0) + f(1.0));

    #pragma omp parallel for reduction(+:sum)
    for (int i = 1; i < N; i++) sum += f((double)(i * h));
    return sum * h;
}

int main(int argc, char* argv[]) {
    struct timespec start, end;
    double time_taken;
    double pi;

    if (argc > 1) {
        int num_threads = atoi(argv[1]);
        if (num_threads <= 0) {
            fprintf(stderr, "Number of threads must be greater than 0.\n");
            return 1;
        }
        if (num_threads > N - 1) num_threads = N - 1;
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads);

        double openMP_start = omp_get_wtime();
        pi = openMPTrapezoidalRule();
        double openMP_end = omp_get_wtime();
        time_taken = openMP_end - openMP_start;
        printf("(OpenMP - %d) Estimated value of pi: %.15f, Time taken: %f seconds\n", num_threads, pi, time_taken);
        
        clock_gettime(CLOCK_MONOTONIC, &start);
        pi = pthreadTrapezoidalRule(num_threads);
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
        printf("(Pthread - %d) Estimated value of pi: %.15f, Time taken: %f seconds\n", num_threads, pi, time_taken);
    }
    else {
        clock_gettime(CLOCK_MONOTONIC, &start);
        pi = seqTrapezoidalRule();
        clock_gettime(CLOCK_MONOTONIC, &end);
        time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        printf("(Sequential) Estimated value of pi: %.15f, Time taken: %f seconds\n", pi, time_taken);
    }
    return 0;
}