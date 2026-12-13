#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

static void child_writes(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    const pid_t child = fork();
    if (child == 0) {
        (void)write(handle, "child\n", 6U);
        _exit(0);
    }
    (void)close(handle);
    (void)waitpid(child, NULL, 0);
}
