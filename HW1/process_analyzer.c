#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>

int main(void) {
    struct timeval start, end;
    

    gettimeofday(&start, NULL); 

    printf("Parent: Creating child process...\n");
    pid_t pid = fork(); 

    if (pid < 0) {
   
        perror("Fork failed");
        exit(1);
    } else if (pid == 0) {
       
        execlp("ls", "ls", "-la", "/proc/self/", NULL);
        
   
        perror("Exec failed");
        exit(1);
    } else {
        int status;
        waitpid(pid, &status, 0);

        gettimeofday(&end, NULL);
        long seconds = (end.tv_sec - start.tv_sec);
        long micros = ((seconds * 1000000) + end.tv_usec) - (start.tv_usec);
        long millis = micros / 1000;

        if (WIFEXITED(status)) {
            printf("Child completed with exit status: %d\n", WEXITSTATUS(status));
        }
        printf("Total execution time: %ld milliseconds\n", millis);
    }
    
    return 0;
}
