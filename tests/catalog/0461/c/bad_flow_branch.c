#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

void branch_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    const pid_t child = fork();
    if (child == 0) {
        (void)write(handle, "child\n", 6U);
        (void)close(handle);
        _exit(0);
    } else {
        (void)write(handle, "parent\n", 7U);
        (void)close(handle);
        (void)waitpid(child, NULL, 0);
    }
}
