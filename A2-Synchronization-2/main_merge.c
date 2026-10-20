#include "p_merge.c"

int main(int argc, char* argv[]) {
    struct timespec start, end;
    int num_threads;

    if (argc > 1) {
        num_threads = atoi(argv[1]);
        if (num_threads <= 0 || num_threads > N) {
            printf("Invalid number of threads. Using default value: %d\n", DEFAULT_NUM_THREADS);
            num_threads = DEFAULT_NUM_THREADS;
        }
    } else num_threads = DEFAULT_NUM_THREADS;
    printf("Using %d threads for merge sort.\n", num_threads);
    
    int** arr = (int**)malloc(NUM_APPROACHES * sizeof(int*));

    for (int i = 0; i < NUM_APPROACHES; i++) arr[i] = (int*)malloc(SIZE * sizeof(int));

    for (int i = 0; i < SIZE; i++) {
        int random_value = rand() % MAX_VAL;
        for (int j = 0; j < NUM_APPROACHES; j++) arr[j][i] = random_value;
    }
    for (int i = 0; i < NUM_APPROACHES; i++) {
        if (i == 0 && num_threads > 0) continue; // Skip sequential if threads are specified
        Approach approach = (Approach)i;
        thread_data_t data = {arr[approach], 0, (SIZE - 1) / 2, SIZE - 1, 0, num_threads};
        void* (*sort_func)(void*) = MERGE_SORT_FUNCS[approach];

        // printf("Original Array: \n");
        // printArray(arr[approach], SIZE);
        clock_gettime(CLOCK_MONOTONIC, &start);
        sort_func(&data);
        clock_gettime(CLOCK_MONOTONIC, &end);
        // printf("Sorted Array: \n");
        // printArray(arr[approach], SIZE);
        printf("Time taken for %s: %f ms\n", APPROACH_NAMES[approach], time_diff_ms(start, end));
        if (num_threads == 0) break; // If no threads are specified, only run the sequential
    }

    for (int i = 0; i < NUM_APPROACHES; i++) free(arr[i]);
    free(arr);

    return 0;
}