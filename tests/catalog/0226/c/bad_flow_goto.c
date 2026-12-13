#include <stdlib.h>
#include <threads.h>

static tss_t goto_key;

int goto_setup(void)
{
    void *buffer;
    if (tss_create(&goto_key, free) != thrd_success) {
        goto fail;
    }
    buffer = malloc(128U);
    if (buffer == NULL || tss_set(goto_key, buffer) != thrd_success) {
        free(buffer);
        goto fail;
    }
    return 0;
fail:
    tss_delete(goto_key);   /* also reached when tss_create failed */
    return -1;
}
