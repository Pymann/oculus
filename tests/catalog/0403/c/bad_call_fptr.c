#include <stdlib.h>
#include <threads.h>

static tss_t fptr_key;
static void *(*fptr_allocator)(size_t) = malloc;

int fptr_init(void)
{
    return tss_create(&fptr_key, NULL);
}

int fptr_attach(size_t size)
{
    return tss_set(fptr_key, fptr_allocator(size));
}
