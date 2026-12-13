#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void xfile_log(const char *text);

void xfile_print(const char *text)
{
    (void)puts(text);
}

void xfile_show_second(const char *path)
{
    char target[128];
    if (readlink(path, target, sizeof target - 1U) != -1) {
        xfile_log(target);
    }
}
