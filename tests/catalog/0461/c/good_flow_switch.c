#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

static void parent_only(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    switch (fork()) {
    case 0:
        (void)close(handle);
        _exit(0);
    default:
        (void)write(handle, "parent\n", 7U);
        (void)close(handle);
        break;
    }
}
