#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static int open_regular(const char *path)
{
    struct stat info = { 0 };
    int result = -1;
    const int handle = open(path, O_RDONLY | O_NOFOLLOW);
    if (handle != -1) {
        if ((fstat(handle, &info) == 0) && S_ISREG(info.st_mode)) {
            result = handle;
        } else {
            (void)close(handle);
        }
    }
    return result;
}
