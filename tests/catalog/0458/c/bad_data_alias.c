#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>

FILE *alias_open(const char *path)
{
    struct stat info;
    const char *name = path;
    if ((lstat(path, &info) != 0) || !S_ISREG(info.st_mode)) {
        return NULL;
    }
    return fopen(name, "r");
}
