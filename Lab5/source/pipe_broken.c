#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define BUFSIZE 256

/*
 * BUG 1: Parent never closes the write end of the pipe.
 * The child waits for EOF on the read end.
 * EOF is only delivered when ALL write ends are closed.
 * Since the parent holds fd[1] open and never closes it,
 * the child's read() will block forever --- it never sees EOF.
 */
void run_with_bug1() {
    int fd[2];
    pipe(fd);
    pid_t pid = fork();

    if (pid == 0) {
        /* Child reads */
        close(fd[1]);   /* child doesn't write */
        char buf[BUFSIZE];
        ssize_t n;
        while ((n = read(fd[0], buf, BUFSIZE - 1)) > 0) {
            buf[n] = '\0';
            printf("[Child-Bug1] Got: %s", buf);
        }
        printf("[Child-Bug1] EOF received, exiting.\n");
        close(fd[0]);
        exit(0);
    } else {
        /* Parent writes then waits */
        close(fd[0]);
        write(fd[1], "Hello\n", 6);
        write(fd[1], "World\n", 6);
        /* BUG 1: fd[1] is never closed --- child never gets EOF */
        printf("[Parent-Bug1] Waiting for child... (this will hang)\n");
        wait(NULL);
        printf("[Parent-Bug1] Done.\n");
    }
}

/*
 * BUG 2: Child does not close the read end (fd[0]) before writing.
 * This is subtle: in this specific program it may not cause an obvious hang
 * because the parent does close fd[1] and the pipe does eventually see EOF.
 * However, leaving unnecessary fds open is dangerous in more complex programs
 * and can cause subtle bugs when the child is exec'd or when signals arrive.
 * Students should identify the missing close(fd[0]) in the child.
 */
void run_with_bug2() {
    int fd[2];
    pipe(fd);
    pid_t pid = fork();

    if (pid == 0) {
        /* Child writes */
        /* BUG 2: Missing close(fd[0]) --- child holds read end open unnecessarily */
        write(fd[1], "Data from child\n", 16);
        close(fd[1]);
        exit(0);
    } else {
        /* Parent reads */
        close(fd[1]);
        char buf[BUFSIZE];
        ssize_t n;
        while ((n = read(fd[0], buf, BUFSIZE - 1)) > 0) {
            buf[n] = '\0';
            printf("[Parent-Bug2] Got: %s", buf);
        }
        close(fd[0]);
        wait(NULL);
        printf("[Parent-Bug2] Done.\n");
    }
}

/*
 * BUG 3: Writing to a pipe whose read end is already closed.
 * This causes SIGPIPE to be sent to the writer.
 * If SIGPIPE is not handled, the default action is to terminate the process.
 * write() also returns -1 with errno = EPIPE.
 */
void run_with_bug3() {
    int fd[2];
    pipe(fd);
    close(fd[0]);   /* BUG 3: read end closed immediately --- no one will read */

    pid_t pid = fork();
    if (pid == 0) {
        /* Ignore SIGPIPE to see the error: without this, the process
         * is silently killed before printf runs. That IS the bug! */
        signal(SIGPIPE, SIG_IGN);
        ssize_t ret = write(fd[1], "Will this work?\n", 16);
        printf("[Child-Bug3] write() returned: %ld\n", ret);
        if (ret < 0) perror("write");
        exit(0);
    } else {
        wait(NULL);
        close(fd[1]);
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <1|2|3>\n", argv[0]);
        printf("  1 = parent never closes write end (hang)\n");
        printf("  2 = child never closes read end\n");
        printf("  3 = write to pipe with no readers (SIGPIPE)\n");
        return 1;
    }
    int bug = atoi(argv[1]);
    if      (bug == 1) run_with_bug1();
    else if (bug == 2) run_with_bug2();
    else if (bug == 3) run_with_bug3();
    else printf("Unknown bug number.\n");
    return 0;
}
