#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static FILE *open_owned(const char *path)
{
    struct stat info;
    FILE *stream = fopen(path, "r");
    if (stream == NULL) {
        return NULL;
    }
    if ((fstat(fileno(stream), &info) != 0) || (info.st_uid != getuid())) {
        (void)fclose(stream);
        return NULL;
    }
    return stream;
}
