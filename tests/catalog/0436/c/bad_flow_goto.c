#include <fcntl.h>
#include <unistd.h>

int goto_read_first(const char *path, char *out)
{
    int handle;
    if (access(path, R_OK) != 0) {
        goto fail;
    }
    handle = open(path, O_RDONLY);
    if (handle == -1) {
        goto fail;
    }
    if (read(handle, out, 1U) != 1) {
        (void)close(handle);
        goto fail;
    }
    return close(handle);
fail:
    return -1;
}
