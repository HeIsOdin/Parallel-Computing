#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int shield_power = 50;  

enum Character {
    LUKE,
    HAN,
    CHEWBACCA,
    LEIA
};

int main() {
    pid_t pid;

    printf("Millennium Falcon: Initial shield power level: %d%%\n\n", shield_power);
    fflush(stdout);

    for (int i = 0; i < 4; i++) {
        pid = fork();
        if (pid < 0) {
            perror("Fork failed");
            fflush(stdout);
            _exit(1);
        } else if (pid == 0) {
            switch (i) {
                case LUKE:
                    printf("Luke: Adjusting shields...\n");
                    shield_power += 25;
                    printf("Luke: Shield power level now at %d%%\n", shield_power);
                    break;
                case HAN:
                    printf("Han: Adjusting shields...\n");
                    shield_power += 20;
                    printf("Han: Shield power level now at %d%%\n", shield_power);
                    break;
                case CHEWBACCA:
                    printf("Chewbacca: Adjusting shields...\n");
                    shield_power += 30;
                    printf("Chewbacca: Shield power level now at %d%%\n", shield_power);
                    break;
                case LEIA:
                    printf("Leia: Adjusting shields...\n");
                    shield_power += 15;
                    printf("Leia: Shield power level now at %d%%\n", shield_power);
                    break;
            }
            _exit(0);
        }
    }
    while (wait(NULL) > 0);
    printf("\nMillennium Falcon: Final shield power level: %d%%\n", shield_power);
    printf("\nMay the forks be with you!\n");
    return 0;
}