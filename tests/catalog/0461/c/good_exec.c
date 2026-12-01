#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void run_tool(const char *path)
{
    int handle = open(path, O_WRONLY | O_APPEND | O_CLOEXEC);
    pid_t child = fork();
    if (child == 0) {
        (void)execl("/bin/true", "true", (char *)NULL);
        _exit(1);
    }
    (void)write(handle, "started\n", 8U);
    (void)close(handle);
}
