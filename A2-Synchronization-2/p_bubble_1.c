// ONE APPROACH OF PARALLELIZING THE ORIGINAL BUBBLE SORT

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define SIZE 100000
#define MAX_VAL 100000

int array[SIZE];
pthread_barrier_t barrier;

typedef struct {
    int thread_id;
    int num_threads;
    int start;
    int end;
} ThreadData;

void printArray() {
    for (int i = 0; i < SIZE; i++) printf("%d ", array[i]);
    printf("\n");
}

void *parallel_bubble(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    int thread_id = data->thread_id;
    int num_threads = data->num_threads;
    int start = data->start;
    int end = data->end;

    for (int pass = 0; pass < SIZE - 1; pass++) {
        for (int j = start; j < end - 1; j++) {
            if (array[j] > array[j + 1]) {
                int temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }

        pthread_barrier_wait(&barrier);

        if (thread_id == 0) {
            int chunk_size = SIZE / num_threads;

            for (int t = 1; t < num_threads; t++) {
                int boundary = t * chunk_size;
                int j = boundary - 1;

                if (array[j] > array[j + 1]) {
                    int temp = array[j];
                    array[j] = array[j + 1];
                    array[j + 1] = temp;
                }
            }
        }

        pthread_barrier_wait(&barrier);
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    struct timespec start, end;
    srand(0);

    for (int i = 0; i < SIZE; i++) array[i] = rand() % MAX_VAL;

    int num_threads = 4;
    if (argc > 1) {
        int raw_num_threads = atoi(argv[1]);

        if (raw_num_threads <= 0 || raw_num_threads > SIZE) {
            printf("Invalid number of threads. Using default value: %d\n", num_threads);
        } else {
            num_threads = raw_num_threads;
        }
    }

    printf("Using %d threads for bubble sort 1.\n", num_threads);

    // printf("Unsorted: ");
    // printArray();

    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[num_threads];
    ThreadData tdata[num_threads];

    if (pthread_barrier_init(&barrier, NULL, num_threads) != 0) {
        fprintf(stderr, "Barrier initialization failed.\n");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_threads; i++) {
        tdata[i].thread_id = i;
        tdata[i].num_threads = num_threads;
        tdata[i].start = i * SIZE / num_threads;
        tdata[i].end = (i + 1) * SIZE / num_threads;

        int result = pthread_create(&threads[i], NULL, parallel_bubble, &tdata[i]);
        if (result != 0) {
            fprintf(stderr, "Failed to create thread %d.\n", i);
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    pthread_barrier_destroy(&barrier);
    clock_gettime(CLOCK_MONOTONIC, &end);

    // printf("Sorted: ");
    // printArray();

    double elapsed_time = (end.tv_sec - start.tv_sec) * 1000.0
        + (end.tv_nsec - start.tv_nsec) / 1000000.0;
    printf("Time taken: %.6f ms\n", elapsed_time);

    return 0;
}
