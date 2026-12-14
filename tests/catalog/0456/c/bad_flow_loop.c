#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void loop_list(const char *const *paths, int count)
{
    char target[256];
    for (int index = 0; index < count; index++) {
        if (readlink(paths[index], target, sizeof target - 1U) > 0) {
            (void)printf("%s -> %s\n", paths[index], target);
        }
    }
}
