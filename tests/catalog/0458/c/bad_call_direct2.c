#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

int direct2_create(const char *path)
{
    struct stat info;
    if (lstat(path, &info) == 0) {
        return -1;
    }
    return creat(path, 0600);
}
