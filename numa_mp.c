#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <numa.h>
#include <numaif.h>
#include <unistd.h>

int main() {
    if (numa_available() < 0) {
        perror("numa_available");
        return 1;
    }

    int max_nodes = numa_max_node();
    if (max_nodes < 1) {
        printf("System does not have at least two NUMA nodes (0 and 1).\n");
        return 1;
    }

    printf("This system has %d NUMA nodes.\n", max_nodes + 1);

    // 1. Define the preferred nodes (e.g., node 0 and 1)
    struct bitmask *nodemask = numa_allocate_nodemask();
    numa_bitmask_setbit(nodemask, 0);
    numa_bitmask_setbit(nodemask, 1);

    // 2. Set the memory policy to MPOL_PREFERRED_MANY
    if (set_mempolicy(MPOL_PREFERRED_MANY, nodemask->maskp, nodemask->size + 1) < 0) {
        perror("set_mempolicy");
        numa_free_nodemask(nodemask);
        return 1;
    }

    printf("Successfully set MPOL_PREFERRED_MANY policy for nodes 0 and 1.\n");
    printf("My PID is: %d\n", getpid());
    printf("Press Enter to allocate memory...\n");
    getchar();

    // 3. Allocate memory, which will trigger the policy
    size_t size = 12 * 1024; // 12 KiB
    char *mem = malloc(size);
    if (!mem) {
        perror("malloc");
        numa_free_nodemask(nodemask);
        return 1;
    }

    // Touch the memory to ensure pages are physically allocated
    for (size_t i = 0; i < size; i++) {
        mem[i] = (char)i;
    }

    printf("Allocated 12 KiB of memory. Check bpftrace output.\n");

    // Clean up
    free(mem);
    numa_free_nodemask(nodemask);

    return 0;
}

