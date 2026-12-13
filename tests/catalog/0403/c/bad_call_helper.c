#include <stdlib.h>
#include <threads.h>

static tss_t helper_key;

static void *helper_buffer(size_t size)
{
    return calloc(1U, size);
}

int helper_attach(void)
{
    if (tss_create(&helper_key, NULL) != thrd_success) {
        return -1;
    }
    return tss_set(helper_key, helper_buffer(256U));
}
