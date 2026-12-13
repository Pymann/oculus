#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#define LOG_TEXT(handle, text) ((void)write((handle), (text), strlen(text)))

void macro_log(const char *path)
{
    const int handle = open(path, O_WRONLY | O_APPEND);
    if (fork() == 0) {
        LOG_TEXT(handle, "child\n");
        _exit(0);
    }
    LOG_TEXT(handle, "parent\n");
    (void)close(handle);
}
