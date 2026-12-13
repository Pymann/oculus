#include <threads.h>

static struct {
    tss_t key;
    int enabled;
} field_cache;

int field_enable(void)
{
    field_cache.enabled = 1;   /* the key is not created here */
    return 0;
}

void *field_lookup(void)
{
    return (field_cache.enabled != 0) ? tss_get(field_cache.key) : NULL;
}
