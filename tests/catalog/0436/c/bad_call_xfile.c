#include <fcntl.h>

int xfile_exists(const char *path);

int xfile_create(const char *path)
{
    if (xfile_exists(path) != 0) {
        return -1;
    }
    return open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
}
