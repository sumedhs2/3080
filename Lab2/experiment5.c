#include <stdio.h>
#include <stdlib.h>

int main(){
    int i=0,j=0,ret;
    ret = fork();
    if(ret ==0){
        printf("Child Starts\n");
        for(i=0;i<500000;i++)
            printf("Child: %d\n",i);
        printf("Child Ends\n");
    }
    else{
        wait(NULL);
        printf("Parent Starts\n");
        for(j=0;j<500000;j++)
            printf("Parent: %d\n",j);
        printf("Parent Ends\n");    

    }
    return 0;
}