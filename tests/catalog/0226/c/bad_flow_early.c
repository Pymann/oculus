#include <stddef.h>
#include <threads.h>

static tss_t early_key;

int early_start(const char *name)
{
    if (name == NULL) {
        return tss_set(early_key, NULL);   /* before the key is created */
    }
    if (tss_create(&early_key, NULL) != thrd_success) {
        return -1;
    }
    return tss_set(early_key, (void *)name);
}
