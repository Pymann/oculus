#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <unistd.h>

char *heap_target(const char *path, size_t size)
{
    char *target = malloc(size + 1U);
    if (target == NULL) {
        return NULL;
    }
    ssize_t length = readlink(path, target, size);
    if (length == -1) {
        free(target);
        return NULL;
    }
    target[length] = '\0';
    return target;
}
