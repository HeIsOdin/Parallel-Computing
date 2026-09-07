#include <stdio.h>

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
    double pi = trapezoidalRule();
    printf("Estimated value of π: %f\n", pi);
    return 0;
}