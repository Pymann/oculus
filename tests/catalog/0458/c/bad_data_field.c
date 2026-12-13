#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>

struct upload {
    const char *target;
    int size;
};

int field_open_target(const struct upload *item)
{
    struct stat info;
    if ((lstat(item->target, &info) == 0) && S_ISLNK(info.st_mode)) {
        return -1;
    }
    return open(item->target, O_WRONLY | O_CREAT | O_TRUNC, 0600);
}
