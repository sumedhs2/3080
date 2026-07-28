#include <stdio.h> 
#include <unistd.h>
#include <sys/wait.h> 

int main(void) { 
    printf("Parent PID: %d\n", getpid()); 
    for (int i=0; i<4; i++) { 
        pid_t pid = fork(); 
        if (pid == 0) {
            
            printf("Child %d: PID=%d, PPID=%d\n", i, getpid(), getppid()); 
            sleep(5);
            return 0; 
        } 
    } 
    

    sleep(5); 
    for (int i=0; i<4; i++) { 
        wait(NULL); 
    } 
    
    return 0; 
} 
