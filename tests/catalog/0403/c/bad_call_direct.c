#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <threads.h>

static tss_t direct_name_key;

int direct_init(void)
{
    return tss_create(&direct_name_key, NULL);
}

int direct_name(const char *name)
{
    return tss_set(direct_name_key, strdup(name));
}
