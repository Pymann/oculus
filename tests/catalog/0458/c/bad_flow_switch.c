#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

int switch_open(const char *path)
{
    struct stat info;
    if (lstat(path, &info) != 0) {
        return -1;
    }
    switch (info.st_mode & S_IFMT) {
    case S_IFREG:
        return open(path, O_RDONLY);
    default:
        return -1;
    }
}
