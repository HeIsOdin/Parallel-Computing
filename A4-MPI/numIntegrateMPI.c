#include <mpi.h>
#include <stdint.h>
#include <stdio.h>

#define N 1000000000LL

double f(double x) {
    return 4.0 / (1.0 + x * x);
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int64_t interior_points = N - 1;
    int64_t start_index = 1 + rank * interior_points / size;
    int64_t end_index = 1 + (rank + 1) * interior_points / size;
    double h = 1.0 / N;

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    double local_sum = 0.0;
    for (int64_t i = start_index; i < end_index; ++i) local_sum += f((double)i * h);

    double total_sum = 0.0;
    MPI_Reduce(&local_sum, &total_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Barrier(MPI_COMM_WORLD);
    double end = MPI_Wtime();

    if (rank == 0) {
        double pi = (0.5 * (f(0.0) + f(1.0)) + total_sum) * h;
        printf("(MPI - %d processes) Estimated value of pi: %.15f, Time taken: %f seconds\n", size, pi, end - start);
    }

    MPI_Finalize();
    return 0;
}
