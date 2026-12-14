#include <fcntl.h>
#include <unistd.h>

static int open_and_probe(const char *path, int *writable)
{
    const int handle = open(path, O_RDONLY);
    if (handle == -1) {
        return -1;
    }
    *writable = (access(path, W_OK) == 0);
    return handle;
}
