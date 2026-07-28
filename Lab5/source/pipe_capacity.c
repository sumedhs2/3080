#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>

/*
 * pipe_capacity.c
 *
 * Measures how much data a pipe can hold before blocking.
 * Sets the write end to non-blocking mode, then writes 1 byte at a time
 * until write() fails with EAGAIN (would block). Reports total bytes written.
 */

int main() {
    int fd[2];
    if (pipe(fd) < 0) { perror("pipe"); exit(1); }

    /* Set write end to non-blocking so we don't hang */
    int flags = fcntl(fd[1], F_GETFL, 0);
    fcntl(fd[1], F_SETFL, flags | O_NONBLOCK);

    printf("Writing 1 byte at a time into the pipe...\n");
    printf("Stopping when write() would block (EAGAIN).\n\n");

    long total = 0;
    char byte = 'X';
    ssize_t ret;

    while ((ret = write(fd[1], &byte, 1)) == 1) {
        total++;
    }

    printf("Pipe filled after %ld bytes.\n", total);
    printf("Pipe capacity on this system: %ld bytes (%.1f KB)\n",
           total, total / 1024.0);

    printf("\nFor comparison, check the kernel's configured maximum:\n");
    printf("  cat /proc/sys/fs/pipe-max-size\n");

    close(fd[0]);
    close(fd[1]);
    return 0;
}
