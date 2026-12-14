#include <stdio.h>
#include <unistd.h>

FILE *alias_open(const char *path)
{
    const char *target = path;
    if (access(path, W_OK) != 0) {
        return NULL;
    }
    return fopen(target, "a");
}
