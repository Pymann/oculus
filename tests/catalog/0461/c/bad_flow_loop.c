#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void loop_progress(const char *path, int steps)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    const pid_t child = fork();
    int step;
    if (child == 0) {
        for (step = 0; step < steps; ++step) {
            (void)write(handle, ".", 1U);
        }
        _exit(0);
    }
    (void)write(handle, "waiting\n", 8U);
    (void)close(handle);
}
