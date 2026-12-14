#include <fcntl.h>

int xfile_is_link(const char *path);

int xfile_open(const char *path)
{
    if (xfile_is_link(path) != 0) {
        return -1;
    }
    return open(path, O_WRONLY | O_TRUNC);
}
