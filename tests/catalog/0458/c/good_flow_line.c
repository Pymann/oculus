#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

static int open_then_size(const char *path, long *size)
{
    struct stat info;
    const int handle = open(path, O_RDONLY | O_NOFOLLOW);
    if (handle == -1) {
        return -1;
    }
    *size = (fstat(handle, &info) == 0) ? (long)info.st_size : -1L;
    return handle;
}
