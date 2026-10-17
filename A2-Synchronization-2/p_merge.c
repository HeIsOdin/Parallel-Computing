#include "p_merge.h"

void* merge(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int* arr = data->arr;
    int l = data->left;
    int r = data->right;
    if (l >= r) return NULL;
    int m = (l + r) / 2;
    int n1 = m - l + 1;
    int n2 = r - m;

    int* L = (int*)malloc(n1 * sizeof(int));
    int* R = (int*)malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[l + i];
    for (int i = 0; i < n2; i++) R[i] = arr[m + 1 + i];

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
    if (l < r) {
        int m = (l + r) / 2;
        thread_data_t left_data = {arr, l, m, data->level};
        thread_data_t right_data = {arr, m + 1, r, data->level};
        merge_sort_seq(&left_data);
        merge_sort_seq(&right_data);
        merge(data);
    }
    return NULL;
}

void* segment_based_merge_sort_p(void* data_struct) {
    thread_data_t* outer_data = (thread_data_t*)data_struct;
    int num_threads = outer_data->num_threads;
    pthread_t threads[num_threads];
    int thread_ids[num_threads];

    for (int i = 0; i < num_threads; i++) {
        thread_ids[i] = i;
        int start = i * SIZE / num_threads;
        int end = (i + 1) * SIZE / num_threads;

        thread_data_t* data = (thread_data_t*)malloc(sizeof(thread_data_t));
        data->arr = outer_data->arr;
        data->left = start;
        data->right = end - 1;
        data->level = 0;

        pthread_create(&threads[i], NULL, merge_sort_seq, data);
    }
    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    outer_data->left = 0;
    outer_data->right = SIZE - 1;
    merge(outer_data);
}

void* recursive_merge_sort_p(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int* arr = data->arr;
    int l = data->left;
    int r = data->right;
    int level = data->level;
    int num_threads = data->num_threads;
    if (l >= r) return NULL;
    if ((1 << level) > num_threads) { // Check if the current level exceeds the maximum number of threads
        printf("Level %d exceeds number of threads %d, switching to sequential sort.\n", level, num_threads);
        merge_sort_seq(data);
        return NULL;
    }
    int m = (l + r) / 2;
    pthread_t left_thread, right_thread;
    thread_data_t left_data = {arr, l, m, level + 1, num_threads};
    thread_data_t right_data = {arr, m + 1, r, level + 1, num_threads};

    pthread_create(&left_thread, NULL, recursive_merge_sort_p, &left_data);
    pthread_create(&right_thread, NULL, recursive_merge_sort_p, &right_data);
    pthread_join(left_thread, NULL);
    pthread_join(right_thread, NULL);
    merge(data);
}

void *thread_pool_worker(void* arg) {
    thread_pool_t* pool = (thread_pool_t*)arg;
    while (1) {
        pthread_mutex_lock(&pool->mutex);
        while (pool->num_tasks == 0 && !pool->shutdown) pthread_cond_wait(&pool->cond_var, &pool->mutex);
        
        if (pool->shutdown && pool->num_tasks == 0) {
            pthread_mutex_unlock(&pool->mutex);
            break;
        }
        thread_pool_task_t task = pool->tasks[pool->head];
        pool->head = (pool->head + 1) % MAX_TASKS;
        pool->num_tasks--;
        pthread_mutex_unlock(&pool->mutex);

        task.function(task.arg);
    }
    return NULL;
}

void* thread_pool_taskgiver(thread_pool_t* pool, void* (*function)(void*), void* arg) {
    pthread_mutex_lock(&pool->mutex);
    while (pool->num_tasks == MAX_TASKS) pthread_cond_wait(&pool->cond_var, &pool->mutex);
    if (pool->shutdown) {
        pthread_mutex_unlock(&pool->mutex);
        return NULL;
    }
    thread_pool_task_t task = {function, arg};
    pool->tasks[pool->tail] = task;
    pool->tail = (pool->tail + 1) % MAX_TASKS;
    pool->num_tasks++;
    pthread_cond_signal(&pool->cond_var);
    pthread_mutex_unlock(&pool->mutex);
    return NULL;
}

void* thread_pool_merge_sort(void* data_struct) {
    thread_data_t* data = (thread_data_t*)data_struct;
    int num_threads = data->num_threads;
    thread_pool_t pool;
    pool.head = pool.tail = pool.num_tasks = pool.workers = 0;
    pool.threads = (pthread_t*)malloc(num_threads * sizeof(pthread_t));
    pthread_mutex_init(&pool.mutex, NULL);
    pthread_cond_init(&pool.cond_var, NULL);
    pool.shutdown = 0;
    while (pool.workers < num_threads) {
        pthread_create(&pool.threads[pool.workers], NULL, thread_pool_worker, &pool);
        pool.workers++;
    }
    thread_pool_taskgiver(&pool, merge, data);
    pthread_mutex_lock(&pool.mutex);
    pool.shutdown = 1;
    pthread_mutex_unlock(&pool.mutex);
    pthread_cond_broadcast(&pool.cond_var);
    for (int i = 0; i < num_threads; i++) pthread_join(pool.threads[i], NULL);
    free(pool.threads);
    pthread_mutex_destroy(&pool.mutex);
    pthread_cond_destroy(&pool.cond_var);
    merge(data);
    return NULL;
}

void printArray(int* arr, int n) {
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");
}

double time_diff_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_nsec - start.tv_nsec) / 1000000.0;
}