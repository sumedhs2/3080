#include <stdlib.h>
#include <stdio.h>
#include <signal.h>

int main(){
    execl("/bin/ls", "ls", NULL);
    printf("What happended?\n");
    return 0;
}