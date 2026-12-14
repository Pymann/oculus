#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

static int send_to_parent(char *reply, size_t size)
{
    int ends[2];
    if (pipe(ends) != 0) {
        return -1;
    }
    if (fork() == 0) {
        (void)close(ends[0]);
        (void)write(ends[1], "ok", 2U);
        _exit(0);
    }
    (void)close(ends[1]);
    (void)read(ends[0], reply, size);
    return close(ends[0]);
}
