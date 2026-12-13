#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

static void emit(int handle, const char *text)
{
    (void)write(handle, text, strlen(text));
}

void helper_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    if (fork() == 0) {
        emit(handle, "child\n");
        _exit(0);
    }
    emit(handle, "parent\n");
    (void)close(handle);
}
