#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>

static FILE *open_logged(const char *path)
{
    struct stat info;
    if (stat(path, &info) == 0) {
        (void)fprintf(stderr, "opening %s (%ld bytes)\n", path, (long)info.st_size);
    }
    return fopen(path, "r");
}
