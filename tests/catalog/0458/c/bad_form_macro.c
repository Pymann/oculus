#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>

#define IS_SYMLINK(path, info) ((lstat((path), &(info)) == 0) && S_ISLNK((info).st_mode))

FILE *macro_append(const char *path)
{
    struct stat info;
    if (IS_SYMLINK(path, info)) {
        return NULL;
    }
    return fopen(path, "a");
}
