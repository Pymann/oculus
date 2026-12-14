#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void precision_show(const char *path)
{
    char target[128];
    ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length != -1) {
        (void)printf("%.*s\n", (int)length, target);   /* bounded by the result */
    }
}
