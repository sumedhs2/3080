#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main (int argc, char** argv){
    printf("Process ID is: %d\n", getpid());
    printf("Parent process ID is: %d\n", getppid());
    sleep(120);
    printf("I am awake.\n");
    return 0;

}