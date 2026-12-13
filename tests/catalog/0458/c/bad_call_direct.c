#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

FILE *direct_open_owned(const char *path)
{
    struct stat info;
    if ((stat(path, &info) != 0) || (info.st_uid != getuid())) {
        return NULL;
    }
    return fopen(path, "r");
}
