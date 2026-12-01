#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

FILE *open_if_readable(const char *path)
{
    if (access(path, R_OK) == 0) {
        return fopen(path, "r");
    }
    return NULL;
}

int open_existing(const char *path)
{
    int missing = access(path, F_OK);
    if (missing != 0) {
        return -1;
    }
    return open(path, O_WRONLY);
}
