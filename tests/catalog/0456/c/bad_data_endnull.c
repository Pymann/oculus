#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void endnull_show(const char *path)
{
    char target[64];
    if (readlink(path, target, sizeof target - 1U) != -1) {
        target[sizeof target - 1U] = '\0';   /* bytes after the result stay undefined */
        (void)puts(target);
    }
}
