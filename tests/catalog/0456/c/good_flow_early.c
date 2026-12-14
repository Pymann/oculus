#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <unistd.h>

long early_target_length(const char *path)
{
    char target[128];
    ssize_t length = readlink(path, target, sizeof target);
    if ((length < 0) || ((size_t)length >= sizeof target)) {
        return -1;   /* error or possibly truncated */
    }
    target[length] = '\0';
    return (long)strlen(target);
}
