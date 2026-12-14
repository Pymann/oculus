#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int goto_open_private(const char *path)
{
    struct stat info;
    if (lstat(path, &info) != 0) {
        goto fail;
    }
    if ((info.st_mode & (S_IRWXG | S_IRWXO)) != 0U) {
        goto fail;
    }
    return open(path, O_RDONLY);
fail:
    return -1;
}
