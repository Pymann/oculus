#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

int branch_open(const char *path)
{
    struct stat info;
    int handle;
    if ((lstat(path, &info) == 0) && !S_ISLNK(info.st_mode)) {
        handle = open(path, O_WRONLY | O_APPEND);
    } else {
        handle = -1;
    }
    return handle;
}
