#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main (){
    fork();
    fork();
    usleep(1);
    printf("Process %d's parent process ID is %d\n", getpid(),getppid());
   // sleep(2);
    return 0;


}