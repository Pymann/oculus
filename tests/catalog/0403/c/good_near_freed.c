#include <stdlib.h>
#include <threads.h>

static tss_t freed_key;

int freed_init(void)
{
    return tss_create(&freed_key, NULL);
}

/* each thread releases its own value before it ends */
int freed_worker(void *argument)
{
    char *scratch = malloc(512U);
    (void)argument;
    if (scratch == NULL) {
        return -1;
    }
    (void)tss_set(freed_key, scratch);
    /* ... work that reads tss_get(freed_key) ... */
    (void)tss_set(freed_key, NULL);
    free(scratch);
    return 0;
}
