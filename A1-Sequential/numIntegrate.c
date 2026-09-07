#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <time.h>

#define N 100000 // intervals

double f(double x) {
    return 4.0 / (1.0 + x * x); // Function to integrate
}

double trapezoidalRule() {
    double h = 1.0 / N; // Width of each interval
    double sum = 0.5 * (f(0) + f(1)); // Initial sum with endpoints

    for (int i = 1; i < N; i++) {
        double x = i * h;
        sum += f(x);
    }

    return sum * h; // Final approximation of the integral
}

int main() {
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    double pi = trapezoidalRule();
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Estimated value of π: %f\n, Time taken: %f seconds\n", pi, time_taken); // Expected output: Estimated value of π: 3.141593
    return 0;
}