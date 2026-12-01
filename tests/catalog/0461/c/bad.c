#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void log_both(const char *path)
{
    int handle = open(path, O_WRONLY | O_APPEND);
    pid_t child = fork();
    if (child == 0) {
        (void)write(handle, "child\n", 6U);
        _exit(0);
    }
    (void)write(handle, "parent\n", 7U);
    (void)close(handle);
}
