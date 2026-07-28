#include <stdlib.h>
#include <stdio.h>
#include <signal.h>

int main(){
    int i=0, child;
    child = fork();
    if(child == 0){
        while(1){
            i++;
            printf("Child at count %d\n", i);
            usleep(100000); // Sleep for 100 milliseconds
        }
        }
        else{
            printf("Parent sleeping\n");
            sleep(10);
            kill(child, SIGTERM);
            printf("Child has been Killed. Waiting for it...\n");
            wait(NULL);
            printf("done\n");

        }
        return 0;
}