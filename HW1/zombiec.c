#include <stdio.h> 
#include <stdlib.h> 
#include <unistd.h> 
#include <sys/types.h> 

int main(void) { 
    for (int i=0; i<3; i++) { 
        pid_t rc = fork(); 
        if (rc==0) { 

            printf("Child %d alive (pid=%d, original ppid=%d)\n", i, getpid(), getppid()); 
            

            sleep(10); 
            

            printf("Child %d waking up (pid=%d, new ppid=%d)\n", i, getpid(), getppid());
            exit(0); 
        } 
    } 
    

    printf("Parent exiting immediately... (pid=%d)\n", getpid());
    

    return 0;
}
