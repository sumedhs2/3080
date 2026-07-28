#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

static int signal_count = 0;

void handler(int sig) {
    signal_count++;
    printf("[Handler] Caught signal %d (total caught: %d)\n", sig, signal_count);
    fflush(stdout);
}

int main() {
    signal(SIGINT,  handler);
    signal(SIGTERM, handler);

    printf("PID = %d\n", getpid());
    printf("Send me signals! (SIGINT=2, SIGTERM=15)\n");
    printf("I will run until killed with SIGKILL (9).\n\n");

    while (1) {
        printf("Running... signal_count = %d\n", signal_count);
        sleep(3);
    }
    return 0;
}
