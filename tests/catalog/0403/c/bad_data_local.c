#include <stdlib.h>
#include <threads.h>

static tss_t local_key;

int local_attach(void)
{
    tss_dtor_t cleanup = NULL;
    if (tss_create(&local_key, cleanup) != thrd_success) {
        return -1;
    }
    return tss_set(local_key, malloc(48U));
}
