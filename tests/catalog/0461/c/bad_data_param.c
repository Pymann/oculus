#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

void param_spawn(int handle)
{
    if (fork() == 0) {
        (void)write(handle, "child\n", 6U);
        _exit(0);
    }
    (void)write(handle, "parent\n", 7U);
}
