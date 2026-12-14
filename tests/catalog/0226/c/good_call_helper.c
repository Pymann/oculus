#include <stdlib.h>
#include <threads.h>

static tss_t scratch_key;

static int scratch_init(void)
{
    return tss_create(&scratch_key, free);
}

int scratch_begin(void)
{
    void *buffer;
    if (scratch_init() != thrd_success) {
        return -1;
    }
    buffer = malloc(256U);
    if (buffer == NULL) {
        return -1;
    }
    return tss_set(scratch_key, buffer);
}
