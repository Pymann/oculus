#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void branch_show(const char *path, int trim)
{
    char target[128];
    ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length == -1) {
        return;
    }
    if (trim != 0) {
        target[length] = '\0';
    }
    (void)puts(target);   /* not terminated when trim is 0 */
}
