#include <stdio.h>
#include <stdlib.h>
#include <threads.h>

static tss_t wrap_key;

static void *wrap_alloc(size_t size)
{
    void *block = malloc(size);
    if (block == NULL) {
        (void)fputs("out of memory\n", stderr);
        abort();
    }
    return block;
}

int wrap_attach(void)
{
    if (tss_create(&wrap_key, NULL) != thrd_success) {
        return -1;
    }
    return tss_set(wrap_key, wrap_alloc(100U));
}
