// ANOTHER APPROACH OF PARALLELIZING BUBBLE SORT
// Uses Odd-Even Transposition / Brick Sort

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define SIZE 100000
#define MAX_VAL 100000

int *array;
int array_size;
pthread_barrier_t barrier;

typedef struct {
    int thread_id;
    int num_threads;
} thread_data_t;

void printArray(int *arr, int n) {
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");
}

void *parallel_odd_even(void *arg) {
    thread_data_t *data = (thread_data_t *)arg;
    int thread_id = data->thread_id;
    int num_threads = data->num_threads;

    for (int phase = 0; phase < array_size; phase++) {
        int parity = phase % 2;

        for (int j = parity + (2 * thread_id); j < array_size - 1; j += 2 * num_threads) {
            if (array[j] > array[j + 1]) {
                int temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }

        pthread_barrier_wait(&barrier);
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    struct timespec start, end;
    array_size = SIZE;
    array = malloc(array_size * sizeof(int));

    if (array == NULL) {
        fprintf(stderr, "malloc failed\n");
        return EXIT_FAILURE;
    }

    srand(0);
    for (int i = 0; i < array_size; i++) array[i] = rand() % MAX_VAL;

    int num_threads = 4;
    if (argc > 1) {
        int raw_num_threads = atoi(argv[1]);

        if (raw_num_threads <= 0 || raw_num_threads > array_size) {
            printf("Invalid number of threads. Using default value: %d\n", num_threads);
        } else {
            num_threads = raw_num_threads;
        }
    }

    printf("Using %d threads for bubble sort 2.\n", num_threads);

    // printf("Unsorted array: ");
    // printArray(array, array_size);

    clock_gettime(CLOCK_MONOTONIC, &start);

    if (pthread_barrier_init(&barrier, NULL, num_threads) != 0) {
        fprintf(stderr, "Barrier initialization failed.\n");
        free(array);
        return EXIT_FAILURE;
    }

    pthread_t threads[num_threads];
    thread_data_t thread_data[num_threads];

    for (int i = 0; i < num_threads; i++) {
        thread_data[i].thread_id = i;
        thread_data[i].num_threads = num_threads;

        int result = pthread_create(&threads[i], NULL, parallel_odd_even, &thread_data[i]);
        if (result != 0) {
            fprintf(stderr, "Failed to create thread %d.\n", i);
            free(array);
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    pthread_barrier_destroy(&barrier);
    clock_gettime(CLOCK_MONOTONIC, &end);

    // printf("Sorted array: ");
    // printArray(array, array_size);

    double elapsed_time = (end.tv_sec - start.tv_sec) * 1000.0
        + (end.tv_nsec - start.tv_nsec) / 1000000.0;
    printf("Time taken: %.6f ms\n", elapsed_time);

    free(array);
    return 0;
}
