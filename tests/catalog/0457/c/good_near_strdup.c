#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int strdup_set_shell(const char *shell)
{
    char entry[64];
    char *copy;
    (void)snprintf(entry, sizeof entry, "SHELL_NAME=%s", shell);
    copy = strdup(entry);
    if (copy == NULL) {
        return -1;
    }
    return putenv(copy);
}
