#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

static char branch_default_entry[] = "COLOR=none";

int branch_set_color(const char *color)
{
    char entry[64];
    char *chosen = branch_default_entry;
    if (color != NULL) {
        (void)snprintf(entry, sizeof entry, "COLOR=%s", color);
        chosen = entry;
    }
    return putenv(chosen);
}
