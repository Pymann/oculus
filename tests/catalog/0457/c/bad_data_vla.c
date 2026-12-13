#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int vla_set_path(const char *path)
{
    const size_t size = strlen(path) + 6U;
    if (size > 1024U) {
        return -1;
    }
    char entry[size];
    (void)snprintf(entry, size, "PATH=%s", path);
    return putenv(entry);
}
