#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

static void separate_files(const char *parent_path, const char *child_path)
{
    int handle;
    if (fork() == 0) {
        handle = open(child_path, O_WRONLY | O_APPEND);
        (void)write(handle, "child\n", 6U);
        _exit(0);
    }
    handle = open(parent_path, O_WRONLY | O_APPEND);
    (void)write(handle, "parent\n", 7U);
    (void)close(handle);
}
