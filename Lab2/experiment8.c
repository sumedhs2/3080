#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(int argc, char** argv){
    int child, status;
    child = fork();
    if(child==0){
        srand(time(NULL));
        if(rand()<RAND_MAX/4){
            kill(getpid(), SIGTERM);

        }
        return rand();
    }
    else{
        wait(&status);
        if(WIFSIGNALED(status)){
            printf("Child exited with status signal %d\n", WEXITSTATUS(status));
        }
        else if (WIFEXITED(status)){
            printf("Child exited with exit code %d\n", WEXITSTATUS(status));
        }

    }
    return 0;
}