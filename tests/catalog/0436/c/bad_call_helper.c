#include <stdio.h>
#include <unistd.h>

static int can_write(const char *path)
{
    return access(path, W_OK) == 0;
}

FILE *helper_append(const char *path)
{
    if (!can_write(path)) {
        return NULL;
    }
    return fopen(path, "a");
}
