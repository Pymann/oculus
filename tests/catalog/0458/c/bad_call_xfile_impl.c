#define _POSIX_C_SOURCE 200809L
#include <sys/stat.h>

int xfile_is_link(const char *path)
{
    struct stat info;
    return (lstat(path, &info) != 0) || S_ISLNK(info.st_mode);
}
