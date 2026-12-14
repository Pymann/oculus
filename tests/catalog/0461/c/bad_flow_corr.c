#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void corr_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    const int is_child = (fork() == 0);
    if (is_child) {
        (void)write(handle, "child\n", 6U);
    } else {
        (void)write(handle, "parent\n", 7U);
    }
    (void)close(handle);
    if (is_child) {
        _exit(0);
    }
}
