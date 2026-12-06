/* CPRE 3080 Project 1. Based on the course UNIX shell starter. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include "parser.h"

#define PROMPT "mysh> "

static int  run_builtin(Command *cmd);
static void run_external(Command *cmd);
static void run_pipe(Command *cmd);
static void apply_redirections(Command *cmd);

/* main()                                                               */

int main(void)
{
    char    line[MAX_LINE];
    Command cmd;

    while (1) {

        printf("%s", PROMPT);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }

        /* Parse the line into a Command struct */
        if (parse_line(line, &cmd) < 0)
            continue;

        if (run_builtin(&cmd) == 0) {
            free_command(&cmd);
            continue;
        }

        if (cmd.has_pipe) {
            run_pipe(&cmd);
            free_command(&cmd);
            continue;
        }

        run_external(&cmd);
        free_command(&cmd);
    }

    return 0;
}

/* Returns zero for a handled built-in, or -1 for an external command. */
static int run_builtin(Command *cmd)
{
    /* Guard: parse_line() guarantees argc >= 1, but be defensive */
    if (cmd->argc == 0 || cmd->argv[0] == NULL)
        return -1;

    /* ---- exit ---- */
    if (strcmp(cmd->argv[0], "exit") == 0) {
        int status = 0;
        if (cmd->argc > 1) {

            char *endptr;
            errno = 0;
            long val = strtol(cmd->argv[1], &endptr, 10);
            if (errno != 0 || *endptr != '\0') {
                fprintf(stderr, "mysh: exit: invalid status '%s'\n", cmd->argv[1]);
                return 0;   /* stay in shell; do not exit on bad argument */
            }
            status = (int)val;
        }
        exit(status);
    }

    /* ---- cd ---- */
    if (strcmp(cmd->argv[0], "cd") == 0) {

        /* If an argument is provided, use it. Otherwise, use $HOME */
        const char *dir = (cmd->argc > 1) ? cmd->argv[1] : getenv("HOME");

        if (!dir) {
            fprintf(stderr, "mysh: cd: HOME not set\n");
            return 0;
        }

        /* chdir changes the directory. It returns -1 on error. */
        if (chdir(dir) < 0) {
            perror("cd");
        }
        return 0;
    }

    /* ---- pwd ---- */
    if (strcmp(cmd->argv[0], "pwd") == 0) {

		char buf[PATH_MAX];

        /* getcwd grabs the absolute path of the current directory */
        if (getcwd(buf, sizeof(buf)) == NULL) {
            perror("pwd");
        } else {
            printf("%s\n", buf);
        }
        return 0;
    }

    /* ---- pid ---- */
    if (strcmp(cmd->argv[0], "pid") == 0) {

		printf("%d\n", (int)getpid());
        return 0;
    }

    /* ---- ppid ---- */
    if (strcmp(cmd->argv[0], "ppid") == 0) {

        printf("%d\n", (int)getppid());
        return 0;
    }

    return -1;  /* not a built-in */
}

/* Run an external command in a child process and report its exit status. */
static void run_external(Command *cmd)
{

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        /* --- CHILD --- */
        apply_redirections(cmd);

        execvp(cmd->argv[0], cmd->argv);
        perror(cmd->argv[0]);
        exit(1);

    } else {
        /* --- PARENT --- */

        printf("[%d] %s\n", pid, cmd->argv[0]);
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status))
          printf("[%d] %s Exit %d\n", pid, cmd->argv[0], WEXITSTATUS(status));

    }
}

/* Set up stdin and stdout before executing the command in the child. */
static void apply_redirections(Command *cmd)
{

  if (cmd->input_file != NULL) {
        int fd_in = open(cmd->input_file, O_RDONLY);
        if (fd_in < 0) {
            perror("open input file");
            exit(1);
        }
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);
    }

    if (cmd->output_file != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd_out = open(cmd->output_file, flags, 0644);
        if (fd_out < 0) {
            perror("open output file");
            exit(1);
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }
}

/* Connect the first child's stdout to the second child's stdin. */
static void run_pipe(Command *cmd)
{

    int pfd[2];
    pipe(pfd);                                // create pipe

    pid_t left = fork();                  // child 1: left side of pipe
    if (left == 0) {
        dup2(pfd[1], STDOUT_FILENO);      // write end -> stdout
        close(pfd[0]); close(pfd[1]);
        execvp(cmd->argv[0], cmd->argv);
        perror(cmd->argv[0]); exit(1);
    }

    pid_t right = fork();                 // child 2: right side of pipe
    if (right == 0) {
        dup2(pfd[0], STDIN_FILENO);       // read end -> stdin
        close(pfd[0]); close(pfd[1]);
        execvp(cmd->pipe_argv[0], cmd->pipe_argv);
        perror(cmd->pipe_argv[0]); exit(1);
    }
    // PARENT: must close BOTH ends before waitpid
    // Viva question: what happens if you forget to close pfd[1] here?
    close(pfd[0]);
    close(pfd[1]);
    waitpid(left,  NULL, 0);
    waitpid(right, NULL, 0);
    //(void)cmd;
    //fprintf(stderr, "mysh: pipes not yet implemented (bonus stage)\n");
}
