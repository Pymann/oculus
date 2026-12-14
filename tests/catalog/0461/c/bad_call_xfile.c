#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>

void xfile_emit(int handle, const char *text);

void xfile_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    if (fork() == 0) {
        xfile_emit(handle, "child\n");
        _exit(0);
    }
    xfile_emit(handle, "parent\n");
    (void)close(handle);
}
