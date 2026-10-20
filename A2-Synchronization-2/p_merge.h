#ifndef PARALLEL_SORTS_H
#define PARALLEL_SORTS_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define SIZE 100000
#define MAX_VAL 100000  // max random number
#define N 12  // max number of threads
#define DEFAULT_NUM_THREADS 0
#define NUM_APPROACHES 4
#define MAX_TASKS 10

typedef struct {
    int* arr;
    int left;
    int middle;
    int right;
    int level;
    int num_threads;
} thread_data_t;

typedef struct {
    int left;
    int right;
} segment_t;

typedef struct {
    void* (*function)(void*);
    void* arg;
} thread_pool_task_t;

typedef struct {
    pthread_t* threads;

    thread_pool_task_t tasks[MAX_TASKS];

    int head;
    int tail;
    int workers;
    int num_tasks;
    int unfinished_tasks;

    pthread_mutex_t mutex;

    pthread_cond_t not_empty;
    pthread_cond_t not_full;
    pthread_cond_t all_done;

    int shutdown;
} thread_pool_t;

typedef enum {SEQUENTIAL, SEGMENT_BASED_PARALLEL, RECURSIVE_PARALLEL, THREAD_POOL_PARALLEL} Approach;

void* merge(void* data);

void* merge_sort_seq(void* data_struct);
void* segment_based_merge_sort_p(void* data_struct);
void* recursive_merge_sort_p(void* data_struct);
void* thread_pool_merge_sort(void* data_struct);
void* thread_pool_worker(void* arg);
void thread_pool_wait(thread_pool_t* pool);
void* thread_pool_taskgiver(thread_pool_t* pool, void* (*function)(void*), void* arg);

void* (*MERGE_SORT_FUNCS[])(void*) = {merge_sort_seq, segment_based_merge_sort_p, recursive_merge_sort_p, thread_pool_merge_sort};
char* APPROACH_NAMES[] = {"Sequential Merge Sort", "Segment-based Parallel Merge Sort", "Recursive Parallel Merge Sort", "Thread Pool Parallel Merge Sort"};
char* APPROACH_FINAL_MESSAGES[] = {
    "Sequential Merge Sort Time: %.3f ms\n",
    "Segment-based Parallel Merge Sort Time: %.3f ms\n",
    "Recursive Parallel Merge Sort Time: %.3f ms\n",
    "Thread Pool Parallel Merge Sort Time: %.3f ms\n"
};

void printArray(int* arr, int n);
double time_diff_ms(struct timespec start, struct timespec end);

#endif