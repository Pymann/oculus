#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

static ssize_t resolve(const char *path, char *buffer, size_t size)
{
    return readlink(path, buffer, size);
}

void wrap_show(const char *path)
{
    char target[128];
    if (resolve(path, target, sizeof target - 1U) != -1) {
        (void)puts(target);
    }
}
