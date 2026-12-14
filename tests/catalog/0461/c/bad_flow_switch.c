#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void switch_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    pid_t child;
    switch (child = fork()) {
    case -1:
        break;
    case 0:
        (void)write(handle, "worker\n", 7U);
        _exit(0);
    default:
        (void)write(handle, "master\n", 7U);
        break;
    }
    (void)close(handle);
}
