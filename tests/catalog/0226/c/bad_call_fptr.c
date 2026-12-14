#include <threads.h>

static tss_t fptr_key;

typedef void *(*fptr_getter)(tss_t);

void *fptr_lookup(void)
{
    fptr_getter get = tss_get;
    return get(fptr_key);   /* fptr_key is never created */
}
