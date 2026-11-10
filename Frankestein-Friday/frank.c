#include <mpi.h>
#include <stdio.h>
#include <unistd.h>

#define TOTAL_PARTS 12
#define WORKERS 3
#define PARTS_PER_WORKER 4

#define TAG_COSTS 0
#define TAG_IDS   1

#define RESET      "\033[0m"
#define BOLD       "\033[1m"
#define RED        "\033[31m"
#define GREEN      "\033[32m"
#define YELLOW     "\033[33m"
#define CYAN       "\033[36m"
#define MAGENTA    "\033[35m"
#define BG_RED     "\033[41m"
#define BG_GREEN   "\033[42m"
#define CLEAR      "\033[H\033[J"

void print_lab(void) {
    printf(MAGENTA BOLD);
    printf("              .-'''-.\n");
    printf("             /  _ _  \\\n");
    printf("            |  / V \\  |\n");
    printf("            |   ___   |      [ FRANKENSTEIN CASTLE ASSEMBLY GRID ]\n");
    printf("             \\  '-'  /\n");
    printf("          ____|=====|____\n");
    printf("         /_______________\\\n");
    printf(RESET);
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    /* Make output appear immediately from each MPI process. */
    setvbuf(stdout, NULL, _IONBF, 0);

    int world_size;
    int world_rank;

    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);

    if (world_size != 4) {
        if (world_rank == 0) {
            printf(RED BOLD "SYSTEM FAILURE: Deploy exactly 4 Castle Nodes! (-np 4)\n" RESET);
        }
        MPI_Finalize();
        return 0;
    }

    /*
        Rank 0 = Dr. Frankenstein / Lab Controller
        Ranks 1-3 = Assembly Nodes

        Each number represents the processing cost
        of one body part in seconds.
    */
    int master_parts[TOTAL_PARTS] = {
        6, 5, 4, 5,
        1, 1, 1, 1,
        1, 1, 1, 1
    };

    const char *part_names[TOTAL_PARTS] = {
        "Brain Core",
        "Heart Chamber",
        "Spinal Column",
        "Neural Interface",
        "Left Arm",
        "Right Arm",
        "Left Leg",
        "Right Leg",
        "Optic Sensor",
        "Power Coupler",
        "Voice Module",
        "Stabilizer"
    };

    int assignments[WORKERS][PARTS_PER_WORKER] = {
        {0, 4, 5, 6},
        {1, 2, 7, 8},
        {3, 9, 10, 11}
    };

    int local_parts[PARTS_PER_WORKER];
    int local_ids[PARTS_PER_WORKER];

    if (world_rank == 0) {
        printf(CLEAR);
        print_lab();

        printf(CYAN "\nDr. Frankenstein is distributing body parts across the castle nodes...\n\n" RESET);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    double start_time = MPI_Wtime();

    if (world_rank == 0) {
        for (int worker = 1; worker <= WORKERS; worker++) {
            int worker_index = worker - 1;

            int send_ids[PARTS_PER_WORKER];
            int send_costs[PARTS_PER_WORKER];

            for (int i = 0; i < PARTS_PER_WORKER; i++) {
                int part_id = assignments[worker_index][i];
                send_ids[i] = part_id;
                send_costs[i] = master_parts[part_id];
            }

            MPI_Send(send_costs, PARTS_PER_WORKER, MPI_INT, worker, TAG_COSTS, MPI_COMM_WORLD);
            MPI_Send(send_ids, PARTS_PER_WORKER, MPI_INT, worker, TAG_IDS, MPI_COMM_WORLD);
        }
    }

    else {
        MPI_Recv(local_parts, PARTS_PER_WORKER, MPI_INT, 0, TAG_COSTS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(local_ids, PARTS_PER_WORKER, MPI_INT, 0, TAG_IDS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        int local_total = 0;

        for (int i = 0; i < PARTS_PER_WORKER; i++) {
            int cost = local_parts[i];
            int id = local_ids[i];

            printf(YELLOW "[Node %d] Assembling %-18s | cost = %d\n" RESET, world_rank, part_names[id], cost);

            sleep(cost);

            printf(GREEN "[Node %d] COMPLETE: %s\n" RESET, world_rank, part_names[id]);

            local_total += cost;
        }

        printf(CYAN "[Node %d] Assembly bay idle after %d seconds of work.\n" RESET, world_rank, local_total);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    double elapsed = MPI_Wtime() - start_time;

    if (world_rank == 0) {
        printf("\n");
        printf(
            BOLD
            "====================================================\n"
            "              CASTLE LAB STATUS\n"
            "====================================================\n"
            RESET
        );

        printf("Total assembly time: %.2f seconds\n", elapsed);

        if (elapsed <= 12.0) printf(BG_GREEN BOLD "\n IT'S ALIVE! THE CREATURE AWAKENS! \n" RESET);
        else {
            printf(BG_RED BOLD "\n POWER FAILURE! ASSEMBLY TOOK TOO LONG! \n" RESET);
            printf(RED "\nLAB DIAGNOSTIC:\n" RESET);
            printf("The creature cannot awaken until every required part is complete.\n");
            printf(CYAN "\nYOUR MISSION:\n" RESET);
            printf("Redesign the program.\n");
        }

        printf(BOLD "====================================================\n" RESET);
    }
    MPI_Finalize();
    return 0;
}