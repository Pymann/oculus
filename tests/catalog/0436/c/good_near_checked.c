#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static int open_own_file(const char *path)
{
    struct stat info;
    const int handle = open(path, O_RDONLY | O_NOFOLLOW);
    if (handle == -1) {
        return -1;
    }
    if ((fstat(handle, &info) != 0) || (info.st_uid != getuid())) {
        (void)close(handle);
        return -1;
    }
    return handle;
}
