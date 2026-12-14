#include <stdlib.h>
#include <threads.h>

static tss_t cleanup_key;

int cleanup_run(void)
{
    if (tss_create(&cleanup_key, free) != thrd_success) {
        return -1;
    }
    (void)tss_set(cleanup_key, malloc(64U));
    /* ... */
    free(tss_get(cleanup_key));   /* tss_delete would not call the destructor */
    (void)tss_set(cleanup_key, NULL);
    tss_delete(cleanup_key);
    return 0;
}
