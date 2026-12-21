// Exercise M8: where the program is in memory. Run it several times, with and without
// address space layout randomisation (Linux: setarch -R ./m08_addresses).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int global_variable;

int main(void) {
    int local_variable = 0;
    void *block = malloc(64);
    printf("code   %p\n", (void *) (uintptr_t) &main);
    printf("data   %p\n", (void *) &global_variable);
    printf("heap   %p\n", block);
    printf("stack  %p\n", (void *) &local_variable);
    free(block);
    return local_variable;
}
