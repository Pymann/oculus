#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

static int open_if_not_link(const char *path)
{
    struct stat info;
    if ((lstat(path, &info) == 0) && S_ISLNK(info.st_mode)) {
        return -1;
    }
    return open(path, O_RDONLY | O_NOFOLLOW);
}
