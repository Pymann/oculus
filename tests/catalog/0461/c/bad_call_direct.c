#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

int direct_split_read(const char *path)
{
    char block[64];
    const int handle = open(path, O_RDONLY);
    const pid_t child = fork();
    if (child == 0) {
        (void)read(handle, block, sizeof block);
        _exit(0);
    }
    (void)read(handle, block, sizeof block);
    return close(handle);
}
