#include <unistd.h>

int xfile_exists(const char *path)
{
    return access(path, F_OK) == 0;
}
