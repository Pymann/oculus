#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int owner_set_root(const char *root)
{
    const size_t size = strlen(root) + 6U;
    char *entry = malloc(size);
    if (entry == NULL) {
        return -1;
    }
    (void)snprintf(entry, size, "ROOT=%s", root);
    return putenv(entry);   /* the environment keeps the allocation */
}
