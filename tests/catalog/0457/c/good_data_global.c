#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

static char global_entry[64];

int global_set_mode(const char *mode)
{
    (void)snprintf(global_entry, sizeof global_entry, "RUN_MODE=%s", mode);
    return putenv(global_entry);
}
