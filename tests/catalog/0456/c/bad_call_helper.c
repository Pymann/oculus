#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

static void report(const char *text)
{
    (void)printf("link: %s\n", text);
}

void helper_show(const char *path)
{
    char target[128];
    if (readlink(path, target, sizeof target - 1U) != -1) {
        report(target);
    }
}
