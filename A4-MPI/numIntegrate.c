#include <mpi.h>
#include <stdint.h>
#include <stdio.h>

#define N 1000000000LL

double f(double x) {
    return 4.0 / (1.0 + x * x);
}

double trapezoidalRule() {
    double h = 1.0 / N;
    double sum = 0.5 * (f(0.0) + f(1.0));

    for (int64_t i = 1; i < N; ++i) sum += f((double)i * h);
    return sum * h;
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    double start = MPI_Wtime();
    double pi = trapezoidalRule();
    double end = MPI_Wtime();

    printf("(Sequential) Estimated value of pi: %.15f, Time taken: %f seconds\n", pi, end - start);

    MPI_Finalize();
    return 0;
}
