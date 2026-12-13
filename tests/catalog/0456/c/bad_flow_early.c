#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <unistd.h>

long early_length(const char *path)
{
    char target[128];
    ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length < 0) {
        return -1;
    }
    return (long)strlen(target);
}
