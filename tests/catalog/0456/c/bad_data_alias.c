#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void alias_show(const char *path)
{
    char target[128];
    const char *text = target;
    if (readlink(path, target, sizeof target - 1U) != -1) {
        (void)puts(text);
    }
}
