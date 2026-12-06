#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>

int init_global = 42; // Initialized global
int uninit_global;    // Uninitialized global (BSS)

int main() {
    int local_var = 10; // Stack variable
    void *heap_mem = malloc(4096); // Heap
    void *mmap_mem = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0); // Mmap

    printf("Code (main function): %p\n", (void*)main);
    printf("Initialized Global: %p\n", (void*)&init_global);
    printf("Uninitialized Global: %p\n", (void*)&uninit_global);
    printf("Heap Allocation: %p\n", heap_mem);
    printf("Mmap Allocation: %p\n", mmap_mem);
    printf("Stack Variable: %p\n", (void*)&local_var);
    
    printf("PID: %d. Sleep for 60 \n", getpid());
    sleep(60);

    free(heap_mem);
    munmap(mmap_mem, 4096);
    return 0;
}
