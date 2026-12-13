#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

static int is_plain_file(const char *path)
{
    struct stat info;
    return (lstat(path, &info) == 0) && S_ISREG(info.st_mode);
}

int helper_open(const char *path)
{
    if (!is_plain_file(path)) {
        return -1;
    }
    return open(path, O_RDWR);
}
