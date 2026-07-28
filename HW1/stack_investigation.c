#include <stdio.h> 
#include <stdlib.h> 

void level3(int *ptr) { 
    int local3 = 300; 
    printf("L3: &local3=%p, &ptr=%p, ptr=%p, *ptr=%d\n", (void *)&local3, (void *)&ptr, (void *)ptr, *ptr);
}

void level2(int x) { 
    int local2 = 200; 
    printf("L2: &local2=%p, &x=%p\n", (void *)&local2, (void *)&x);
    level3(&local2); 
}

void level1(void) { 
    int local1 = 100; 
    printf("L1: &local1=%p\n", (void *)&local1);
    level2(local1); 
}

int main(void) { 
    printf("Stack growing direction investigation:\n"); 
    level1();
    return 0;
}
