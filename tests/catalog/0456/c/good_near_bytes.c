#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

void bytes_write(const char *path, FILE *out)
{
    char target[128];
    ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length > 0) {
        (void)fwrite(target, 1U, (size_t)length, out);   /* bytes, not a string */
    }
}
