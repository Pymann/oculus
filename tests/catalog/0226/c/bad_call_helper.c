#include <threads.h>

static tss_t helper_key;

static void *helper_lookup(void)
{
    return tss_get(helper_key);   /* no function creates helper_key */
}

int helper_has_context(void)
{
    return helper_lookup() != NULL;
}
