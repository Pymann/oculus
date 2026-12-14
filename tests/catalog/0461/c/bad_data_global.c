#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

static int log_handle = -1;

void global_start(const char *path)
{
    log_handle = open(path, O_WRONLY | O_APPEND);
    if (fork() == 0) {
        (void)write(log_handle, "child\n", 6U);
        _exit(0);
    }
    (void)write(log_handle, "parent\n", 7U);
}
