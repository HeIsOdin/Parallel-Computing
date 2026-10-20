#include "p_merge.h"

void* merge(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int* arr = data->arr;
    int l = data->left;
    int m = data->middle;
    int r = data->right;

    int n1 = m - l + 1;
    int n2 = r - m;

    int* L = (int*)malloc(n1 * sizeof(int));
    int* R = (int*)malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[l + i];
    for (int i = 0; i < n2; i++) R[i] = arr[m + 1 + i];
    // printf("DEBUG: Merging left=%d, mid=%d, right=%d: ", l, m, r);
    // printArray(L, n1);
    // printArray(R, n2);

    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        if (L[i] <= R[j]) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
    return NULL;
}

void* merge_sort_seq(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int* arr = data->arr;
    int l = data->left;
    int r = data->right;

    // printf("DEBUG: Thread got: left=%d, right=%d, level=%d: ", l, r, data->level);
    // int* temp = (int*)malloc((r - l + 1) * sizeof(int));
    // for (int i = l; i <= r; i++) temp[i - l] = arr[i];
    // printArray(temp, r - l + 1);
    // free(temp);

    if (l < r) {
        int m = (l + r) / 2;
        int lm = (l + m) / 2;
        int rm = (m + 1 + r) / 2;
        thread_data_t left_data = {arr, l, lm, m, data->level};
        thread_data_t right_data = {arr, m + 1, rm, r, data->level};
        merge_sort_seq(&left_data);
        merge_sort_seq(&right_data);
        data->middle = m; // Set the middle index for merging
        merge(data);
    }
    return NULL;
}

void* segment_based_merge_sort_p(void* data_struct){
    thread_data_t* outer_data = (thread_data_t*)data_struct;

    int* arr = outer_data->arr;
    int num_threads = outer_data->num_threads;

    if (num_threads > SIZE) num_threads = SIZE;

    pthread_t threads[num_threads];
    thread_data_t sort_data[num_threads];
    segment_t segments[num_threads];

    for (int i = 0; i < num_threads; i++) {
        int start = i * SIZE / num_threads;
        int end = (i + 1) * SIZE / num_threads - 1;

        sort_data[i].arr = arr;
        sort_data[i].left = start;
        sort_data[i].middle = (start + end) / 2;
        sort_data[i].right = end;
        sort_data[i].level = 0;
        sort_data[i].num_threads = num_threads;

        segments[i].left = start;
        segments[i].right = end;

        pthread_create(&threads[i], NULL, merge_sort_seq, &sort_data[i]);
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    
    int num_segments = num_threads;

    while (num_segments > 1) {
        int pair_count = num_segments / 2;

        pthread_t merge_threads[pair_count];
        thread_data_t merge_data[pair_count];

        int new_num_segments = pair_count + (num_segments % 2);

        segment_t new_segments[new_num_segments];

        for (int i = 0; i < pair_count; i++) {
            segment_t left_segment = segments[2 * i];
            segment_t right_segment = segments[2 * i + 1];
            merge_data[i].arr = arr;
            merge_data[i].left = left_segment.left;
            merge_data[i].middle = left_segment.right;
            merge_data[i].right = right_segment.right;
            merge_data[i].level = 0;
            merge_data[i].num_threads = num_threads;

            pthread_create(&merge_threads[i], NULL, merge, &merge_data[i]);

            new_segments[i].left = left_segment.left;
            new_segments[i].right = right_segment.right;
        }

        for (int i = 0; i < pair_count; i++) pthread_join(merge_threads[i], NULL);
        
        if (num_segments % 2 != 0) new_segments[new_num_segments - 1] = segments[num_segments - 1];
        
        for (int i = 0; i < new_num_segments; i++) segments[i] = new_segments[i];
        
        num_segments = new_num_segments;
    }
    return NULL;
}

void* recursive_merge_sort_p(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;

    int* arr = data->arr;
    int l = data->left;
    int r = data->right;
    int level = data->level;
    int num_threads = data->num_threads;

    if (l >= r) return NULL;
    int num_elements = r - l + 1;
    if (num_threads > num_elements) num_threads = num_elements;
    if (num_threads <= 1) {
        merge_sort_seq(data);
        return NULL;
    }

    int m = (l + r) / 2;
    int left_threads = num_threads / 2;
    int right_threads = num_threads - left_threads;

    int left_middle = (l + m) / 2;
    int right_middle = (m + 1 + r) / 2;

    thread_data_t left_data = {arr, l, left_middle, m, level + 1, left_threads};
    thread_data_t right_data = {arr, m + 1, right_middle, r, level + 1, right_threads};
    pthread_t left_thread;

    int result = pthread_create(&left_thread, NULL, recursive_merge_sort_p, &left_data);

    if (result != 0) {
        merge_sort_seq(&left_data);
        recursive_merge_sort_p(&right_data);
    }
    else {
        recursive_merge_sort_p(&right_data);
        pthread_join(left_thread, NULL);
    }
    data->middle = m;

    merge(data);
    return NULL;
}

void* thread_pool_worker(void* arg){
    thread_pool_t* pool = (thread_pool_t*)arg;

    while (1) {
        pthread_mutex_lock(&pool->mutex);
        while (pool->num_tasks == 0 && !pool->shutdown) pthread_cond_wait(&pool->not_empty, &pool->mutex);
        
        if (pool->shutdown && pool->num_tasks == 0) {
            pthread_mutex_unlock(&pool->mutex);
            break;
        }

        thread_pool_task_t task = pool->tasks[pool->head];
        pool->head = (pool->head + 1) % MAX_TASKS;
        pool->num_tasks--;
        
        pthread_cond_signal(&pool->not_full);
        pthread_mutex_unlock(&pool->mutex);
        task.function(task.arg);
        pthread_mutex_lock(&pool->mutex);
        pool->unfinished_tasks--;
        if (pool->unfinished_tasks == 0) pthread_cond_broadcast(&pool->all_done);
        pthread_mutex_unlock(&pool->mutex);
    }
    return NULL;
}

void* thread_pool_taskgiver(thread_pool_t* pool, void* (*function)(void*), void* arg) {
    pthread_mutex_lock(&pool->mutex);
    while (pool->num_tasks == MAX_TASKS && !pool->shutdown) pthread_cond_wait(&pool->not_full, &pool->mutex);

    if (pool->shutdown) {
        pthread_mutex_unlock(&pool->mutex);
        return NULL;
    }

    pool->tasks[pool->tail].function = function;
    pool->tasks[pool->tail].arg = arg;
    pool->tail = (pool->tail + 1) % MAX_TASKS;
    pool->num_tasks++;
    pool->unfinished_tasks++;

    pthread_cond_signal(&pool->not_empty);
    pthread_mutex_unlock(&pool->mutex);

    return NULL;
}

void thread_pool_wait(thread_pool_t* pool) {
    pthread_mutex_lock(&pool->mutex);
    while (pool->unfinished_tasks > 0) pthread_cond_wait(&pool->all_done, &pool->mutex);
    pthread_mutex_unlock(&pool->mutex);
}

void* thread_pool_merge_sort(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int* arr = data->arr;
    int num_threads = data->num_threads;

    if (num_threads > SIZE) num_threads = SIZE;

    thread_pool_t pool;
    pool.head = 0;
    pool.tail = 0;
    pool.workers = 0;
    pool.num_tasks = 0;
    pool.unfinished_tasks = 0;
    pool.shutdown = 0;
    pool.threads = malloc(num_threads * sizeof(pthread_t));

    if (pool.threads == NULL) {
        fprintf(stderr, "Could not allocate thread pool.\n");
        return NULL;
    }

    pthread_mutex_init(&pool.mutex, NULL);
    pthread_cond_init(&pool.not_empty, NULL);
    pthread_cond_init(&pool.not_full, NULL);
    pthread_cond_init(&pool.all_done, NULL);

    // Create workers once.
    for (int i = 0; i < num_threads; i++) {
        pthread_create(&pool.threads[i], NULL, thread_pool_worker, &pool);
        pool.workers++;
    }

    thread_data_t* sort_data = malloc(num_threads * sizeof(thread_data_t));
    segment_t* segments = malloc(num_threads * sizeof(segment_t));

    if (sort_data == NULL || segments == NULL) {
        fprintf(stderr, "Could not allocate sort task data.\n");
        free(sort_data);
        free(segments);

        pthread_mutex_lock(&pool.mutex);
        pool.shutdown = 1;
        pthread_mutex_unlock(&pool.mutex);
        pthread_cond_broadcast(&pool.not_empty);

        for (int i = 0; i < pool.workers; i++) {
            pthread_join(pool.threads[i], NULL);
        }

        free(pool.threads);
        return NULL;
    }

    // Sort the initial segments.
    for (int i = 0; i < num_threads; i++) {
        int start = i * SIZE / num_threads;
        int end = (i + 1) * SIZE / num_threads - 1;

        sort_data[i].arr = arr;
        sort_data[i].left = start;
        sort_data[i].middle = (start + end) / 2;
        sort_data[i].right = end;
        sort_data[i].level = 0;
        sort_data[i].num_threads = 1;

        segments[i].left = start;
        segments[i].right = end;

        thread_pool_taskgiver(&pool, merge_sort_seq, &sort_data[i]);
    }

    thread_pool_wait(&pool);
    free(sort_data);

    // Merge sorted segments.
    int num_segments = num_threads;
    while (num_segments > 1) {
        int pair_count = num_segments / 2;
        int new_num_segments = pair_count + (num_segments % 2);
        thread_data_t* merge_data = malloc(pair_count * sizeof(thread_data_t));
        segment_t* new_segments = malloc(new_num_segments * sizeof(segment_t));

        if (merge_data == NULL || new_segments == NULL) {
            fprintf(stderr, "Could not allocate merge task data.\n");
            free(merge_data);
            free(new_segments);
            break;
        }

        for (int i = 0; i < pair_count; i++) {
            segment_t left_segment = segments[2 * i];
            segment_t right_segment = segments[2 * i + 1];

            merge_data[i].arr = arr;
            merge_data[i].left = left_segment.left;
            merge_data[i].middle = left_segment.right;
            merge_data[i].right = right_segment.right;
            merge_data[i].level = 0;
            merge_data[i].num_threads = 1;

            thread_pool_taskgiver(&pool, merge, &merge_data[i]);
            new_segments[i].left = left_segment.left;
            new_segments[i].right = right_segment.right;
        }

        if (num_segments % 2 != 0) {
            new_segments[new_num_segments - 1] = segments[num_segments - 1];
        }

        thread_pool_wait(&pool);
        free(merge_data);
        free(segments);
        segments = new_segments;
        num_segments = new_num_segments;
    }

    free(segments);
    thread_pool_wait(&pool);

    pthread_mutex_lock(&pool.mutex);
    pool.shutdown = 1;
    pthread_mutex_unlock(&pool.mutex);
    pthread_cond_broadcast(&pool.not_empty);

    for (int i = 0; i < pool.workers; i++) {
        pthread_join(pool.threads[i], NULL);
    }

    free(pool.threads);
    pthread_mutex_destroy(&pool.mutex);
    pthread_cond_destroy(&pool.not_empty);
    pthread_cond_destroy(&pool.not_full);
    pthread_cond_destroy(&pool.all_done);

    return NULL;
}

void printArray(int* arr, int n) {
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");
}

double time_diff_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_nsec - start.tv_nsec) / 1000000.0;
}