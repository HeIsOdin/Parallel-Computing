#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#define SIZE 100000000
#define NUM_THREADS 4

int arr[SIZE];
long long partialSums[NUM_THREADS] = {0}; // Array to store partial sums for each thread

// Entry function for each thread
void* sumPart(void* arg) {
    // Divide the work for each thread based on their id and let them compute partial sums
    int thread_id = *(int*)arg;
    int begin = thread_id * SIZE / NUM_THREADS;
    int finish = (thread_id + 1) * SIZE / NUM_THREADS;
    long long sum = 0;
    for (int i = begin; i < finish; i++) sum += arr[i];
    partialSums[thread_id] = sum; 
    return NULL;
}

int main() {
    struct timespec start, end;
    // Initialize the array
    for (int i = 0; i < SIZE; i++) arr[i] = i + 1;

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // Create threads to compute partial sums
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, sumPart, &(thread_ids[i]));
    }

    // Wait for all threads to finish
    for (int i = 0; i < NUM_THREADS; i++) pthread_join(threads[i], NULL);
    
    // Combine the partial sums from all threads
    long long totalSum = 0;
    for (int i = 0; i < NUM_THREADS; i++) totalSum += partialSums[i];
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Print the total sum; Expected output: 5000000050000000
    printf("Total Sum of first %d numbers is: %lld\n", SIZE, totalSum);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken: %f seconds\n", time_taken);

    return 0;
}