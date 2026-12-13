#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

void fullsize_show(const char *path, void (*show)(const char *))
{
    char target[64];
    ssize_t length = readlink(path, target, sizeof target);
    if (length != -1) {
        target[length] = '\0';   /* length can be 64 */
        show(target);
    }
}
