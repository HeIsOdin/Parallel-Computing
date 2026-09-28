#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/wait.h>

#define NUM_PROCESSES 4

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <N>\n", argv[0]);
        return 1;
    }
    
    int N = atoi(argv[1]);
    int *arr = malloc(N * sizeof(int));
    if (!arr) {
        perror("Error: malloc failed");
        return 1;
    }
    //printf("Calculating sum of first %d numbers using %d processes...\n", N, NUM_PROCESSES);

    for (int i = 0; i < N; i++) arr[i] = i + 1;

    struct timespec start, end;
    int pipefd[NUM_PROCESSES][2];
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < NUM_PROCESSES; i++) {
        struct timespec c_start, c_end;
        clock_gettime(CLOCK_MONOTONIC, &c_start);
        if (pipe(pipefd[i]) == -1) {
            perror("Error: pipe failed");
            return 1;
        }
        pid_t p = fork();

        if (p < 0) {
            perror("Error: fork failed");
            return 1;
        } else if (p == 0) {
            for (int k = 0; k <= i; k++) {
                if (k == i) {
                    close(pipefd[k][0]);   // Keep only this pipe's write end
                } else {
                    close(pipefd[k][0]);
                    close(pipefd[k][1]);
                }
            }
            int begin = i * N / NUM_PROCESSES;
            int finish = (i + 1) * N / NUM_PROCESSES;
            long long sum = 0;                
            for(int j = begin; j < finish; j++) sum += arr[j];
            write(pipefd[i][1], &sum, sizeof(long long));
            close(pipefd[i][1]);
            clock_gettime(CLOCK_MONOTONIC, &c_end);
            double t = (c_end.tv_sec - c_start.tv_sec) + (c_end.tv_nsec - c_start.tv_nsec) / 1e9;
            p = getpid();
            printf("[%d] PID: %d, Partial sum: %lld, Duration: %f seconds\n", i, p, sum, t);
            free(arr);
            return 0;
        }
    }
    for(int i = 0; i < NUM_PROCESSES; i++) close(pipefd[i][1]);
    free(arr);
    //printf("Waiting for child processes to finish...\n");
    while(wait(NULL) > 0);
    long long sum = 0;
    for(int i = 0; i < NUM_PROCESSES; i++) {
        long long partial_sum;
        read(pipefd[i][0], &partial_sum, sizeof(long long));
        close(pipefd[i][0]);
        sum += partial_sum;
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    printf("Total sum of first %d natural numbers is: %lld\n", N, sum);
    double duration = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Total duration: %f seconds\n", duration);
    
    return 0;
}