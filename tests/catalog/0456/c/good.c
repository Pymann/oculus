#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

void show(const char *text);

static void show_link(const char *path)
{
    char target[256] = { 0 };
    const ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length != -1) {
        target[length] = '\0';
        show(target);
    }
}
